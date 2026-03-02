#include "SMT_Solver.h"
#include <iostream>
#include <cctype>
#include <algorithm>
#include <random>
#include <ctime>

SMT_Solver::SMT_Solver(Theory* t) : theory_engine(t), next_var_id(1) {}

/**
 * Helper: Remove whitespace and comments from input
 */
std::string SMT_Solver::preprocessInput(const std::string& input) {
    std::string result;
    bool in_comment = false;
    
    for (size_t i = 0; i < input.size(); i++) {
        if (input[i] == '/' && i + 1 < input.size() && input[i+1] == '/') {
            in_comment = true;
            i++; // skip second slash
            continue;
        }
        if (in_comment) {
            if (input[i] == '\n') {
                in_comment = false;
            }
            continue;
        }
        if (!std::isspace(input[i]) || result.empty() || result.back() != ' ') {
            if (std::isspace(input[i])) {
                result += ' ';
            } else {
                result += input[i];
            }
        }
    }
    return result;
}

/**
 * Helper: Extract the next token from position pos
 */
std::string SMT_Solver::nextToken(const std::string& str, size_t& pos) {
    // Skip whitespace
    while (pos < str.size() && std::isspace(str[pos])) {
        pos++;
    }
    
    if (pos >= str.size()) return "";
    
    // Check for parentheses
    if (str[pos] == '(' || str[pos] == ')') {
        return std::string(1, str[pos++]);
    }
    
    // Extract alphanumeric token
    size_t start = pos;
    while (pos < str.size() && !std::isspace(str[pos]) && 
           str[pos] != '(' && str[pos] != ')') {
        pos++;
    }
    
    return str.substr(start, pos - start);
}

/**
 * Parse an S-expression formula recursively
 * Returns a ParsedFormula structure
 */
SMT_Solver::ParsedFormula SMT_Solver::parseExpression(const std::string& str, size_t& pos) {
    ParsedFormula formula;
    
    std::string token = nextToken(str, pos);
    
    if (token != "(") {
        std::cerr << "Error: Expected '(' but got '" << token << "'" << std::endl;
        return formula;
    }
    
    // Get operator
    formula.op = nextToken(str, pos);
    
    // Parse arguments based on operator
    if (formula.op == "and" || formula.op == "or") {
        // Binary boolean operator - expect 2 formula arguments
        formula.is_theory_atom = false;
        formula.subformulas.push_back(parseExpression(str, pos));
        formula.subformulas.push_back(parseExpression(str, pos));
    }
    else if (formula.op == "not") {
        // Unary boolean operator - expect 1 formula argument
        formula.is_theory_atom = false;
        formula.subformulas.push_back(parseExpression(str, pos));
    }
    else if (formula.op == "=") {
        // Theory atom - expect 2 term arguments
        formula.is_theory_atom = true;
        formula.args.push_back(nextToken(str, pos));
        formula.args.push_back(nextToken(str, pos));
    }
    else {
        std::cerr << "Error: Unknown operator '" << formula.op << "'" << std::endl;
    }
    
    token = nextToken(str, pos);
    if (token != ")") {
        std::cerr << "Error: Expected ')' but got '" << token << "'" << std::endl;
    }
    
    return formula;
}

/**
 * Convert parsed formula to CNF and register theory atoms
 */
void SMT_Solver::processFormula(const ParsedFormula& formula, std::vector<Clause>& cnf_clauses) {
    if (formula.is_theory_atom) {
        // This is a theory atom (e.g., "x1=x2")
        // Create a boolean variable for it
        std::string atom_str = formula.args[0] + "=" + formula.args[1];
        
        // Register with theory
        TheoryAtom atom = theory_engine->parseAtom(atom_str, next_var_id);
        atom_map[next_var_id] = atom.formula;
        
        next_var_id++;
    }
    else {
        // Boolean operator - process recursively
        if (formula.op == "and") {
            processFormula(formula.subformulas[0], cnf_clauses);
            processFormula(formula.subformulas[1], cnf_clauses);
        }
        else if (formula.op == "or") {
            // For now, simplified - full CNF conversion is more complex
            processFormula(formula.subformulas[0], cnf_clauses);
            processFormula(formula.subformulas[1], cnf_clauses);
        }
        else if (formula.op == "not") {
            processFormula(formula.subformulas[0], cnf_clauses);
        }
    }
}

void SMT_Solver::initialize(const std::string& input) {
    std::string cleaned = preprocessInput(input);
    size_t pos = 0;
    ParsedFormula formula = parseExpression(cleaned, pos);
    
    std::vector<Clause> cnf_clauses;
    processFormula(formula, cnf_clauses);
    
    // TODO: Actually convert to CNF and add to SAT solver
    // For now we just parse and register atoms
}

bool SMT_Solver::readFromFile(const std::string& filename) {
    std::ifstream file(filename);
    if (!file.is_open()) {
        std::cerr << "Error: Could not open file " << filename << std::endl;
        return false;
    }
    
    std::string content((std::istreambuf_iterator<char>(file)),
                        std::istreambuf_iterator<char>());
    file.close();
    
    initialize(content);
    return true;
}

std::string SMT_Solver::formulaToString(const ParsedFormula& formula, int indent) const {
    std::string result;
    std::string indentStr(indent * 2, ' ');
    
    result += indentStr + "Formula:\n";
    result += indentStr + "  Operator: " + formula.op + "\n";
    result += indentStr + "  Is Theory Atom: " + std::string(formula.is_theory_atom ? "yes" : "no") + "\n";
    
    if (formula.is_theory_atom) {
        result += indentStr + "  Args: ";
        for (const auto& arg : formula.args) {
            result += arg + " ";
        }
        result += "\n";
    } else {
        result += indentStr + "  Subformulas:\n";
        for (const auto& sub : formula.subformulas) {
            result += formulaToString(sub, indent + 1);
        }
    }
    
    return result;
}

void SMT_Solver::parseAndPrint(const std::string& input) {
    std::string cleaned = preprocessInput(input);
    std::cout << "Cleaned input: " << cleaned << std::endl << std::endl;
    
    size_t pos = 0;
    ParsedFormula formula = parseExpression(cleaned, pos);
    
    std::cout << "Parsed formula structure:" << std::endl;
    std::cout << formulaToString(formula, 0) << std::endl;
    
    // Process and show registered atoms
    std::vector<Clause> cnf_clauses;
    processFormula(formula, cnf_clauses);
    
    std::cout << "Registered theory atoms:" << std::endl;
    for (const auto& pair : atom_map) {
        std::cout << "  Variable " << pair.first << " -> " << pair.second << std::endl;
    }
}

SolverResult SMT_Solver::solve() {
    while (true) {
        // Line 4 in Algorithm 3.3.1: Get assignment from SAT solver [cite: 187, 230]
        SolverResult res = sat_engine.solve();
        
        if (res == SolverResult::UNSATISFIABLE) {
            return SolverResult::UNSATISFIABLE; // [cite: 183]
        }

        // Line 7: DEDUCTION checks if Th(alpha) is satisfiable [cite: 193, 230]
        Assignment alpha = sat_engine.getAssignment();
        theory_engine->reset();
        for (auto& lit : alpha) {
            theory_engine->addLiteral(lit);
        }

        if (theory_engine->check() == SolverResult::SATISFIABLE) {
            return SolverResult::SATISFIABLE; // [cite: 194]
        } else {
            // Line 9: Conflict found, add blocking clause e(t) to B [cite: 194, 230]
            std::vector<Literal> conflict = theory_engine->explain();
            Clause blocking_clause;
            for (auto& lit : conflict) {
                blocking_clause.push_back(!lit); // Negate to block the assignment [cite: 199]
            }
            sat_engine.addClause(blocking_clause);
        }
    }
}

std::string SMT_Solver::generateRandomFormula(const std::vector<std::string>& bool_vars, const std::vector<std::string>& theory_vars, int num_clauses, int max_clause_size, int num_theory_atoms, unsigned int seed) {
    if (bool_vars.empty() && theory_vars.empty()) {
        return "";
    }
    
    std::mt19937 rng(seed == 0 ? std::time(nullptr) : seed);
    
    // Generate boolean part using SAT_Solver's method if available
    std::string boolean_part = "";
    if (!bool_vars.empty() && num_clauses > 0) {
        // Create simple boolean clauses
        boolean_part = "(and";
        std::uniform_int_distribution<int> var_dist(0, bool_vars.size() - 1);
        std::uniform_int_distribution<int> size_dist(1, max_clause_size);
        std::uniform_int_distribution<int> neg_dist(0, 1);
        
        for (int i = 0; i < num_clauses; ++i) {
            int clause_size = size_dist(rng);
            boolean_part += " (or";
            for (int j = 0; j < clause_size; ++j) {
                std::string var = bool_vars[var_dist(rng)];
                if (neg_dist(rng) == 1) {
                    boolean_part += " (not " + var + ")";
                } else {
                    boolean_part += " " + var;
                }
            }
            boolean_part += ")";
        }
        boolean_part += ")";
    }
    
    // Generate theory part - this would need to call the specific theory's generator
    // For now, just return the boolean part or indicate theory atoms are needed
    if (num_theory_atoms > 0 && !theory_vars.empty()) {
        // This is a placeholder - in practice, you'd call the specific theory's generator
        std::string combined = "(and";
        if (!boolean_part.empty() && boolean_part != "(and)") {
            combined += " " + boolean_part;
        }
        // Add theory atoms here based on the specific theory type
        combined += ")";
        return combined;
    }
    
    return boolean_part;
}