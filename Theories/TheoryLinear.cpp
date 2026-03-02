#include "TheoryLinear.h"
#include <iostream>
#include <sstream>
#include <cctype>
#include <algorithm>
#include <set>

TheoryLinear::TheoryLinear() : num_vars(0), num_original_vars(0) {}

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
    int conflict_id = checkLRA(active_constraints);
    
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
    clearLRA();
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
        
        addLRAConstraint(var_id, lhs_terms, c.constant, c.op);
        
        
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
    
    // Find the operator: <, <=, =, >=, >, !=
    size_t op_pos = std::string::npos;
    std::string op;
    
    // Check for two-character operators first
    size_t pos_ge = trimmed.find(">=");
    size_t pos_le = trimmed.find("<=");
    size_t pos_ne = trimmed.find("!=");
    
    if (pos_ge != std::string::npos) {
        op_pos = pos_ge;
        op = ">=";
    } else if (pos_le != std::string::npos) {
        op_pos = pos_le;
        op = "<=";
    } else if (pos_ne != std::string::npos) {
        op_pos = pos_ne;
        op = "!=";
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
        // Skip operators and separators (but not negative signs)
        if (token == "*" || token == "+") {
            continue;
        }
        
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
                // Skip tokens that can't be parsed (like "!" from "!=")
            }
        }
    }
    
    // If we ended with a coefficient that wasn't followed by a variable, it's a constant
    if (has_coef) {
        constant -= coef * sign;
    }
}

// ============================================================================
// LRA Simplex Solver Implementation (inlined from LRA_Solver)
// ============================================================================

void TheoryLinear::addLRAConstraint(int constraint_id, 
                                    const std::vector<std::pair<double, int>>& lhs,
                                    double rhs, 
                                    const std::string& op) {
    LRAConstraint c;
    c.id = constraint_id;
    c.lhs = lhs;
    c.rhs = rhs;
    c.op = op;
    lra_constraints.push_back(c);
}

void TheoryLinear::clearLRA() {
    lra_constraints.clear();
    tableau.clear();
    rhs_column.clear();
    basis.clear();
    objective.clear();
    row_to_constraint.clear();
    num_vars = 0;
    num_original_vars = 0;
}

void TheoryLinear::buildTableau(const std::vector<std::pair<int, bool>>& active_constraints) {
    // Step 1: Collect active constraints and determine variable count
    std::map<int, int> var_to_col;
    int num_unique_vars = 0;
    
    std::vector<std::pair<LRAConstraint, bool>> active;
    for (const auto& ac : active_constraints) {
        for (const auto& c : lra_constraints) {
            if (c.id == ac.first) {
                active.push_back({c, ac.second});
                for (const auto& term : c.lhs) {
                    if (var_to_col.find(term.second) == var_to_col.end()) {
                        var_to_col[term.second] = num_unique_vars++;
                    }
                }
                break;
            }
        }
    }
    
    // Each original variable becomes TWO columns: x_pos and x_neg
    int num_rows = active.size();
    num_original_vars = num_unique_vars * 2;
    num_vars = num_original_vars + num_rows;
    
    // Initialize tableau
    tableau.assign(num_rows, std::vector<double>(num_vars, 0.0));
    rhs_column.assign(num_rows, EpsilonBound(0.0, 0));
    basis.assign(num_rows, -1);
    row_to_constraint.assign(num_rows, -1);
    
    // Step 2: Fill tableau
    for (int i = 0; i < num_rows; i++) {
        const LRAConstraint& c = active[i].first;
        bool is_true = active[i].second;
        row_to_constraint[i] = c.id;
        
        EpsilonBound rhs_bound;
        std::vector<std::pair<double, int>> coeffs = c.lhs;
        double rhs_val = c.rhs;
        
        if (c.op == "<=") {
            if (is_true) {
                rhs_bound = EpsilonBound(rhs_val, 0);
            } else {
                for (auto& term : coeffs) {
                    term.first = -term.first;
                }
                rhs_bound = EpsilonBound(-rhs_val, -1);
            }
        } else if (c.op == ">=") {
            if (is_true) {
                for (auto& term : coeffs) {
                    term.first = -term.first;
                }
                rhs_bound = EpsilonBound(-rhs_val, 0);
            } else {
                rhs_bound = EpsilonBound(rhs_val, -1);
            }
        } else if (c.op == "<") {
            if (is_true) {
                rhs_bound = EpsilonBound(rhs_val, -1);
            } else {
                for (auto& term : coeffs) {
                    term.first = -term.first;
                }
                rhs_bound = EpsilonBound(-rhs_val, 0);
            }
        } else if (c.op == ">") {
            if (is_true) {
                for (auto& term : coeffs) {
                    term.first = -term.first;
                }
                rhs_bound = EpsilonBound(-rhs_val, -1);
            } else {
                rhs_bound = EpsilonBound(rhs_val, 0);
            }
        } else if (c.op == "=") {
            if (is_true) {
                rhs_bound = EpsilonBound(rhs_val, 0);
            } else {
                rhs_bound = EpsilonBound(0.0, 0);
                coeffs.clear();
            }
        } else if (c.op == "!=") {
            if (is_true) {
                rhs_bound = EpsilonBound(0.0, 0);
                coeffs.clear();
            } else {
                rhs_bound = EpsilonBound(rhs_val, 0);
            }
        }
        
        for (const auto& term : coeffs) {
            int base_col = var_to_col[term.second];
            int pos_col = base_col * 2;
            int neg_col = base_col * 2 + 1;
            
            tableau[i][pos_col] = term.first;
            tableau[i][neg_col] = -term.first;
        }
        
        int slack_col = num_original_vars + i;
        tableau[i][slack_col] = 1.0;
        basis[i] = slack_col;
        rhs_column[i] = rhs_bound;
    }
}

bool TheoryLinear::phase1() {
    std::vector<int> negative_rows;
    for (int i = 0; i < (int)rhs_column.size(); i++) {
        if (rhs_column[i] < EpsilonBound(0.0, 0)) {
            negative_rows.push_back(i);
        }
    }
    
    if (negative_rows.empty()) {
        return true;
    }
    
    int num_artificials = negative_rows.size();
    int old_num_vars = num_vars;
    num_vars += num_artificials;
    
    for (auto& row : tableau) {
        row.resize(num_vars, 0.0);
    }
    
    for (int row_idx : negative_rows) {
        for (int col = 0; col < num_vars; col++) {
            tableau[row_idx][col] = -tableau[row_idx][col];
        }
        rhs_column[row_idx].q = -rhs_column[row_idx].q;
        rhs_column[row_idx].k = -rhs_column[row_idx].k;
    }
    
    objective.assign(num_vars, 0.0);
    for (int k = 0; k < num_artificials; k++) {
        int row = negative_rows[k];
        int art_col = old_num_vars + k;
        
        tableau[row][art_col] = 1.0;
        basis[row] = art_col;
        objective[art_col] = 1.0;
    }
    
    for (int k = 0; k < num_artificials; k++) {
        int row = negative_rows[k];
        for (int col = 0; col < num_vars; col++) {
            objective[col] -= tableau[row][col];
        }
    }
    
    int pivot_count = 0;
    int max_pivots = 1000 * (int)tableau.size();
    
    while (pivot_count < max_pivots) {
        int entering = selectEntering();
        if (entering == -1) {
            break;
        }
        
        int leaving_row = selectLeaving(entering);
        if (leaving_row == -1) {
            return false;
        }
        
        pivot(entering, leaving_row);
        pivot_count++;
    }
    
    if (pivot_count >= max_pivots) {
        return false;
    }
    
    for (int k = 0; k < num_artificials; k++) {
        int art_col = old_num_vars + k;
        for (int row = 0; row < (int)basis.size(); row++) {
            if (basis[row] == art_col) {
                if (std::abs(rhs_column[row].q) > 1e-12 || std::abs(rhs_column[row].k) > 1e-12) {
                    return false;
                }
            }
        }
    }
    
    num_vars = old_num_vars;
    for (auto& row : tableau) {
        row.resize(num_vars);
    }
    objective.clear();
    
    return true;
}

void TheoryLinear::pivot(int entering, int leaving_row) {
    double pivot_elem = tableau[leaving_row][entering];
    
    if (std::abs(pivot_elem) < 1e-12) {
        return;
    }
    
    for (int col = 0; col < num_vars; col++) {
        tableau[leaving_row][col] /= pivot_elem;
    }
    rhs_column[leaving_row].q /= pivot_elem;
    rhs_column[leaving_row].k /= pivot_elem;
    
    basis[leaving_row] = entering;
    
    for (int row = 0; row < (int)tableau.size(); row++) {
        if (row == leaving_row) continue;
        
        double factor = tableau[row][entering];
        if (std::abs(factor) < 1e-12) continue;
        
        for (int col = 0; col < num_vars; col++) {
            tableau[row][col] -= factor * tableau[leaving_row][col];
        }
        rhs_column[row].q -= factor * rhs_column[leaving_row].q;
        rhs_column[row].k -= factor * rhs_column[leaving_row].k;
    }
    
    if (!objective.empty()) {
        double obj_factor = objective[entering];
        if (std::abs(obj_factor) > 1e-12) {
            for (int col = 0; col < num_vars; col++) {
                objective[col] -= obj_factor * tableau[leaving_row][col];
            }
        }
    }
}

int TheoryLinear::selectEntering() {
    if (objective.empty()) return -1;
    
    int best = -1;
    double best_coef = -1e-12;
    
    for (int col = 0; col < num_vars; col++) {
        if (objective[col] < best_coef) {
            best_coef = objective[col];
            best = col;
        }
    }
    
    return best;
}

int TheoryLinear::selectLeaving(int entering) {
    int best_row = -1;
    double best_ratio = 1e100;
    
    for (int row = 0; row < (int)tableau.size(); row++) {
        double coef = tableau[row][entering];
        
        if (coef > 1e-12) {
            double ratio = rhs_column[row].q / coef;
            
            if (ratio < best_ratio) {
                best_ratio = ratio;
                best_row = row;
            }
        }
    }
    
    return best_row;
}

int TheoryLinear::findConflictingConstraint() {
    for (int row = 0; row < (int)rhs_column.size(); row++) {
        if (rhs_column[row] < EpsilonBound(0.0, 0)) {
            return row_to_constraint[row];
        }
    }
    
    for (int row = 0; row < (int)basis.size(); row++) {
        if (basis[row] >= num_original_vars) {
            return row_to_constraint[row];
        }
    }
    
    if (!row_to_constraint.empty()) {
        return row_to_constraint[0];
    }
    
    return -1;
}

int TheoryLinear::checkLRA(const std::vector<std::pair<int, bool>>& active_constraints) {
    if (active_constraints.empty()) {
        return -1;
    }
    
    buildTableau(active_constraints);
    bool feasible = phase1();
    
    if (!feasible) {
        int conflict_id = findConflictingConstraint();
        return conflict_id;
    }
    
    return -1;
}
