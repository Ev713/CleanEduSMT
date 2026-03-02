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
        // Boolean operators - recursively parse all subformulas until closing paren
        formula.is_theory_atom = false;
        std::string peek;
        while (true) {
            // Peek at next token
            size_t saved_pos = pos;
            peek = nextToken(str, pos);
            if (peek == ")") {
                // End of operator arguments
                pos = saved_pos; // restore position, closing paren handled below
                break;
            }
            pos = saved_pos; // restore position for parseExpression
            formula.subformulas.push_back(parseExpression(str, pos));
        }
    }
    else if (formula.op == "not") {
        // Unary boolean operator - expect 1 formula argument
        formula.is_theory_atom = false;
        formula.subformulas.push_back(parseExpression(str, pos));
    }
    else {
        // Everything else is a theory atom - read all tokens until closing paren
        formula.is_theory_atom = true;
        formula.args.push_back(formula.op); // First token is part of the atom
        std::string token;
        while (true) {
            size_t saved_pos = pos;
            token = nextToken(str, pos);
            if (token == ")") {
                pos = saved_pos; // restore position, closing paren handled below
                break;
            }
            formula.args.push_back(token);
        }
    }
    
    token = nextToken(str, pos);
    if (token != ")") {
        std::cerr << "Error: Expected ')' but got '" << token << "'" << std::endl;
    }
    
    return formula;
}

/**
 * Helper: convert formula to string for atom caching
 */
std::string SMT_Solver::formulaToAtomString(const ParsedFormula& formula) const {
    if (formula.is_theory_atom) {
        // Join all tokens with spaces
        std::string result;
        for (size_t i = 0; i < formula.args.size(); i++) {
            if (i > 0) result += " ";
            result += formula.args[i];
        }
        return result;
    }
    return "";
}

/**
 * Tseitin encoding: convert formula tree to CNF
 * 
 * The algorithm works bottom-up:
 * 1. For theory atoms (leaves), allocate a fresh variable (or reuse from cache)
 * 2. For boolean operators, recurse on children, allocate a fresh variable,
 *    and add clauses that enforce the equivalence between the fresh variable
 *    and the operator applied to its children.
 * 
 * Returns the literal representing this (sub)formula.
 */
Literal SMT_Solver::tseitin(const ParsedFormula& formula) {
    // Case 1: Theory atom (leaf node)
    if (formula.is_theory_atom) {
        std::string atom_str = formulaToAtomString(formula);
        
        // Check cache: if we've seen this atom before, reuse its variable
        if (atom_cache.find(atom_str) != atom_cache.end()) {
            int var_id = atom_cache[atom_str];
            return Literal{var_id, true};  // positive literal
        }
        
        // Fresh variable for this atom
        int p = next_var_id++;
        atom_cache[atom_str] = p;
        atom_map[p] = atom_str;
        
        // Register with theory solver
        theory_engine->parseAtom(atom_str, p);
        
        return Literal{p, true};
    }
    
    // Case 2: NOT operator
    if (formula.op == "not") {
        Literal c = tseitin(formula.subformulas[0]);  // recurse on child
        int p = next_var_id++;
        
        // Encode p ↔ ¬c
        // Forward: p → ¬c means (¬p ∨ ¬c)
        sat_engine.addClause({!Literal{p, true}, !c});
        // Backward: ¬c → p means (c ∨ p)
        sat_engine.addClause({c, Literal{p, true}});
        
        return Literal{p, true};
    }
    
    // Case 3: AND operator
    if (formula.op == "and") {
        std::vector<Literal> children;
        for (const auto& subformula : formula.subformulas) {
            children.push_back(tseitin(subformula));
        }
        
        int p = next_var_id++;
        
        // Encode p ↔ (c1 ∧ c2 ∧ ... ∧ cn)
        // Forward: p → ci for each child (¬p ∨ ci)
        for (const auto& ci : children) {
            sat_engine.addClause({!Literal{p, true}, ci});
        }
        
        // Backward: (c1 ∧ c2 ∧ ... ∧ cn) → p means (p ∨ ¬c1 ∨ ¬c2 ∨ ... ∨ ¬cn)
        Clause backward_clause;
        backward_clause.push_back(Literal{p, true});
        for (const auto& ci : children) {
            backward_clause.push_back(!ci);
        }
        sat_engine.addClause(backward_clause);
        
        return Literal{p, true};
    }
    
    // Case 4: OR operator
    if (formula.op == "or") {
        std::vector<Literal> children;
        for (const auto& subformula : formula.subformulas) {
            children.push_back(tseitin(subformula));
        }
        
        int p = next_var_id++;
        
        // Encode p ↔ (c1 ∨ c2 ∨ ... ∨ cn)
        // Forward: ci → p for each child (¬ci ∨ p)
        for (const auto& ci : children) {
            sat_engine.addClause({!ci, Literal{p, true}});
        }
        
        // Backward: p → (c1 ∨ c2 ∨ ... ∨ cn) means (¬p ∨ c1 ∨ c2 ∨ ... ∨ cn)
        Clause backward_clause;
        backward_clause.push_back(!Literal{p, true});
        for (const auto& ci : children) {
            backward_clause.push_back(ci);
        }
        sat_engine.addClause(backward_clause);
        
        return Literal{p, true};
    }
    
    // Unknown operator
    std::cerr << "Error: Unknown operator in Tseitin encoding: " << formula.op << std::endl;
    return Literal{-1, true};
}

void SMT_Solver::initialize(const std::string& input) {
    // Reset state
    atom_map.clear();
    atom_cache.clear();
    next_var_id = 1;
    
    std::string cleaned = preprocessInput(input);
    size_t pos = 0;
    ParsedFormula formula = parseExpression(cleaned, pos);
    
    // Important: Set the number of variables BEFORE using Tseitin encoding
    // We'll update this as we allocate more variables
    sat_engine.setNumVars(1);  // Start with at least 1 variable
    
    // Use Tseitin encoding to convert to CNF
    Literal root = tseitin(formula);
    
    // Now that all variables are allocated, update SAT solver
    sat_engine.setNumVars(next_var_id - 1);
    
    // Add unit clause asserting the root must be true
    sat_engine.addClause({root});
    
    std::cout << "[SMT_Solver] Tseitin encoding complete:" << std::endl;
    std::cout << "  Total variables allocated: " << (next_var_id - 1) << std::endl;
    std::cout << "  Root variable: " << root.var_id << " (must be " << (root.is_pos ? "true" : "false") << ")" << std::endl;
    std::cout << "  Theory atoms registered: " << atom_map.size() << std::endl;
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

SolverResult SMT_Solver::solve() {
    int iteration = 0;
    while (true) {
        iteration++;
        if (iteration > 10) {
            std::cerr << "[SMT_Solver] Loop iteration " << iteration << std::endl;
        }
        if (iteration > 100) {
            std::cerr << "[SMT_Solver] ERROR: Too many iterations, likely infinite loop!" << std::endl;
            return SolverResult::UNKNOWN;
        }
        
        // Line 4 in Algorithm 3.3.1: Get assignment from SAT solver [cite: 187, 230]
        SolverResult res = sat_engine.solve();
        
        if (res == SolverResult::UNSATISFIABLE) {
            return SolverResult::UNSATISFIABLE; // [cite: 183]
        }

        // Line 7: DEDUCTION checks if Th(alpha) is satisfiable [cite: 193, 230]
        Assignment alpha = sat_engine.getAssignment();
        
        if (iteration > 10) {
            std::cerr << "[SMT_Solver] SAT assignment: ";
            for (const auto& lit : alpha) {
                std::cerr << "var" << lit.var_id << (lit.is_pos ? "=T " : "=F ");
            }
            std::cerr << std::endl;
        }
        
        theory_engine->reset();
        
        // Only pass theory atoms to the theory solver, not structural variables
        for (auto& lit : alpha) {
            if (atom_map.find(lit.var_id) != atom_map.end()) {
                theory_engine->addLiteral(lit);
            }
        }

        SolverResult theory_result = theory_engine->check();
        
        if (theory_result == SolverResult::SATISFIABLE) {
            return SolverResult::SATISFIABLE; // [cite: 194]
        } else if (theory_result == SolverResult::UNKNOWN) {
            return SolverResult::UNKNOWN;
        } else {
            // Line 9: Conflict found, add blocking clause e(t) to B [cite: 194, 230]
            std::vector<Literal> conflict = theory_engine->explain();
            
            if (conflict.empty()) {
                std::cerr << "[SMT_Solver] ERROR: Theory returned UNSAT but conflict is empty!" << std::endl;
                return SolverResult::UNSATISFIABLE;
            }
            
            if (iteration > 10) {
                std::cerr << "[SMT_Solver] Theory conflict, size=" << conflict.size() << ": ";
                for (const auto& c : conflict) {
                    std::cerr << "var" << c.var_id << (c.is_pos ? "=T " : "=F ");
                }
                std::cerr << std::endl;
            }
            
            Clause blocking_clause;
            for (auto& lit : conflict) {
                blocking_clause.push_back(!lit); // Negate to block the assignment [cite: 199]
            }
            sat_engine.addClause(blocking_clause);
        }
    }
}
