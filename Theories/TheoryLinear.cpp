#include "TheoryLinear.h"
#include <iostream>
#include <sstream>
#include <cctype>
#include <algorithm>

TheoryLinear::TheoryLinear() {}

TheoryLinear::~TheoryLinear() {}

void TheoryLinear::addLiteral(Literal lit) {
    current_literals.push_back(lit);
}

SolverResult TheoryLinear::check() {
    if (current_literals.empty()) {
        return SolverResult::SATISFIABLE;
    }
    
    // Build active constraints list for LRA solver
    std::vector<std::pair<int, bool>> active_constraints;
    for (const auto& lit : current_literals) {
        active_constraints.push_back({lit.var_id, lit.is_pos});
    }
    
    // Check using LRA solver
    int conflict_id = lra_solver.check(active_constraints);
    
    if (conflict_id == -1) {
        conflict_core.clear();
        return SolverResult::SATISFIABLE;
    } else {
        // Build conflict core with the negation of the conflicting constraint
        conflict_core.clear();
        for (const auto& lit : current_literals) {
            if (lit.var_id == conflict_id) {
                conflict_core.push_back({lit.var_id, !lit.is_pos});
                break;
            }
        }
        return SolverResult::UNSATISFIABLE;
    }
}

std::vector<Literal> TheoryLinear::explain() {
    return conflict_core;
}

void TheoryLinear::reset() {
    current_literals.clear();
    conflict_core.clear();
    constraints.clear();
    lra_solver.clear();
}

std::vector<Literal> TheoryLinear::propagate() {
    return {};
}

TheoryAtom TheoryLinear::parseAtom(const std::string& formula, int var_id) {
    TheoryAtom atom;
    atom.var_id = var_id;
    atom.formula = formula;
    
    try {
        Constraint c = parseConstraintString(formula);
        c.var_id = var_id;
        c.is_negated = false;
        constraints.push_back(c);
        // Add to LRA solver
        std::vector<std::pair<double, int>> lhs_terms;
        for (const auto& coef_pair : c.coefficients) {
            // Extract variable id from variable name (e.g., "x1" -> 1)
            std::string var_name = coef_pair.first;
            if (var_name.length() > 1 && var_name[0] == 'x') {
                int var_num = std::stoi(var_name.substr(1));
                lhs_terms.push_back({coef_pair.second, var_num});
            }
        }
        
        lra_solver.addConstraint(var_id, lhs_terms, c.constant, c.op);
        
        
        std::cout << "[TheoryLinear] Parsed constraint (var" << var_id << "): ";
        for (const auto& coef : c.coefficients) {
            std::cout << coef.second << "*" << coef.first << " ";
        }
        std::cout << c.op << " " << c.constant << std::endl;
    } catch (const std::exception& e) {
        std::cerr << "[TheoryLinear] Parse error: " << e.what() << std::endl;
    }
    
    return atom;
}

TheoryLinear::Constraint TheoryLinear::parseConstraintString(const std::string& formula) {
    Constraint c;
    c.constant = 0;
    
    // Don't remove spaces - we need them to separate tokens
    std::string trimmed = formula;
    
    // Find the operator: <, <=, =, >=, >
    size_t op_pos = std::string::npos;
    std::string op;
    
    // Check for two-character operators first
    size_t pos_ge = trimmed.find(">=");
    size_t pos_le = trimmed.find("<=");
    
    if (pos_ge != std::string::npos) {
        op_pos = pos_ge;
        op = ">=";
    } else if (pos_le != std::string::npos) {
        op_pos = pos_le;
        op = "<=";
    } else {
        // Single character operators
        for (size_t i = 0; i < trimmed.size(); i++) {
            if (trimmed[i] == '<' || trimmed[i] == '>' || trimmed[i] == '=') {
                op_pos = i;
                op = trimmed[i];
                break;
            }
        }
    }
    
    if (op_pos == std::string::npos) {
        throw std::runtime_error("No operator found in: " + formula);
    }
    
    c.op = op;
    
    // Split into left and right sides
    std::string left = trimmed.substr(0, op_pos);
    std::string right = trimmed.substr(op_pos + op.length());
    
    // Parse left side (move to left side of inequality)
    parseLinearExpression(left, c.coefficients, c.constant, 1.0);
    
    // Parse right side (move to left side, so negate)
    parseLinearExpression(right, c.coefficients, c.constant, -1.0);
    
    return c;
}

void TheoryLinear::parseLinearExpression(const std::string& expr, 
                                         std::map<std::string, double>& coefficients,
                                         double& constant,
                                         double sign) {
    if (expr.empty()) return;
    
    std::istringstream iss(expr);
    std::string token;
    double coef = 0.0;
    bool has_coef = false;
    
    while (iss >> token) {
        // Check if token is a variable (starts with 'x' followed by digits)
        if (!token.empty() && token[0] == 'x' && token.length() > 1 && isdigit(token[1])) {
            // This is a variable
            if (!has_coef) {
                coef = 1.0;  // Implicit coefficient of 1
            }
            coefficients[token] += coef * sign;
            has_coef = false;
            coef = 0.0;
        } else {
            // This should be a number (coefficient or constant)
            try {
                double num = std::stod(token);
                if (has_coef) {
                    // Previous coefficient wasn't followed by a variable, so it's a constant
                    constant -= coef * sign;
                }
                coef = num;
                has_coef = true;
            } catch (...) {
                std::cerr << "[TheoryLinear] Warning: could not parse token: " << token << std::endl;
            }
        }
    }
    
    // If we ended with a coefficient that wasn't followed by a variable, it's a constant
    if (has_coef) {
        constant -= coef * sign;
    }
}

bool TheoryLinear::checkFeasibility() {
    // Placeholder - not implemented yet
    return true;
}
