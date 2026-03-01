#include "TheoryStrings.h"
#include <iostream>
#include <sstream>
#include <cctype>

TheoryStrings::TheoryStrings() {}

TheoryStrings::~TheoryStrings() {}

void TheoryStrings::addLiteral(Literal lit) {
    current_literals.push_back(lit);
}

SolverResult TheoryStrings::check() {
    // TODO: solve - implement actual string solving algorithm
    // For now, return UNKNOWN to indicate no solving logic is implemented
    return SolverResult::UNKNOWN;
}

std::vector<Literal> TheoryStrings::explain() {
    // TODO: solve - return actual conflict explanation when UNSAT is detected
    return {};
}

void TheoryStrings::reset() {
    // Clear active literals but keep registered equations
    current_literals.clear();
    conflict_core.clear();
}

std::vector<Literal> TheoryStrings::propagate() {
    // TODO: solve - implement theory propagation if needed
    return {};
}

TheoryAtom TheoryStrings::parseAtom(const std::string& atom_str, int var_id) {
    TheoryAtom atom;
    atom.var_id = var_id;
    atom.formula = atom_str;
    
    try {
        // Parse the word equation
        auto [lhs, rhs] = parseWordEquation(atom_str);
        
        // Create and store the WordEquation
        WordEquation eq(var_id, false, lhs, rhs);
        registered_equations[var_id] = eq;
        
        std::cout << "[TheoryStrings] Parsed equation (var" << var_id << "): "
                  << wordToString(lhs) << " = " << wordToString(rhs) << std::endl;
    } catch (const std::exception& e) {
        std::cerr << "[TheoryStrings] Parse error: " << e.what() << std::endl;
    }
    
    return atom;
}

std::vector<TheoryStrings::WordEquation> TheoryStrings::getEquations() const {
    std::vector<WordEquation> active_equations;
    
    for (const auto& lit : current_literals) {
        auto it = registered_equations.find(lit.var_id);
        if (it != registered_equations.end()) {
            WordEquation eq = it->second;
            // Update the is_negated flag based on literal polarity
            eq.is_negated = !lit.is_pos;
            active_equations.push_back(eq);
        }
    }
    
    return active_equations;
}

void TheoryStrings::printState() const {
    std::cout << "[TheoryStrings] Current active equations:" << std::endl;
    
    auto active = getEquations();
    if (active.empty()) {
        std::cout << "  (none)" << std::endl;
        return;
    }
    
    for (const auto& eq : active) {
        std::cout << "  var" << eq.var_id << ": ";
        if (eq.is_negated) {
            std::cout << "NOT(";
        }
        std::cout << wordToString(eq.lhs) << " = " << wordToString(eq.rhs);
        if (eq.is_negated) {
            std::cout << ")";
        }
        std::cout << std::endl;
    }
}

std::pair<TheoryStrings::Word, TheoryStrings::Word> 
TheoryStrings::parseWordEquation(const std::string& equation_str) {
    // Find the '=' separator
    size_t eq_pos = equation_str.find('=');
    if (eq_pos == std::string::npos) {
        throw std::runtime_error("No '=' found in equation: " + equation_str);
    }
    
    std::string lhs_str = equation_str.substr(0, eq_pos);
    std::string rhs_str = equation_str.substr(eq_pos + 1);
    
    Word lhs = parseWord(lhs_str);
    Word rhs = parseWord(rhs_str);
    
    return {lhs, rhs};
}

TheoryStrings::Word TheoryStrings::parseWord(const std::string& word_str) {
    Word word;
    
    size_t i = 0;
    while (i < word_str.length()) {
        // Skip whitespace
        while (i < word_str.length() && std::isspace(word_str[i])) {
            i++;
        }
        
        if (i >= word_str.length()) break;
        
        // Check for quoted string constant
        if (word_str[i] == '"') {
            // Find closing quote
            size_t start = i + 1;
            i++;
            while (i < word_str.length() && word_str[i] != '"') {
                i++;
            }
            if (i >= word_str.length()) {
                throw std::runtime_error("Unterminated string constant");
            }
            
            std::string constant = word_str.substr(start, i - start);
            word.push_back(StringTerm(StringTerm::CONSTANT, constant));
            i++; // Skip closing quote
        }
        // Check for variable (identifier)
        else if (std::isalpha(word_str[i]) || word_str[i] == '_') {
            size_t start = i;
            while (i < word_str.length() && 
                   (std::isalnum(word_str[i]) || word_str[i] == '_')) {
                i++;
            }
            
            std::string variable = word_str.substr(start, i - start);
            word.push_back(StringTerm(StringTerm::VARIABLE, variable));
        }
        // Check for + operator (concatenation)
        else if (word_str[i] == '+') {
            i++; // Just skip it, it's implicit in the Word structure
        }
        else {
            // Unknown character, skip it
            i++;
        }
    }
    
    return word;
}

std::string TheoryStrings::wordToString(const Word& word) const {
    if (word.empty()) {
        return "ε";  // Empty word
    }
    
    std::ostringstream oss;
    for (size_t i = 0; i < word.size(); i++) {
        if (i > 0) {
            oss << " · ";  // Concatenation operator
        }
        
        const StringTerm& term = word[i];
        if (term.isConstant()) {
            oss << "\"" << term.value << "\"";
        } else {
            oss << term.value;
        }
    }
    
    return oss.str();
}
