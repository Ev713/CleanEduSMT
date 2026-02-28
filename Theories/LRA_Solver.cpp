#include "LRA_Solver.h"
#include <iostream>
#include <algorithm>
#include <cmath>
#include <map>

LRA_Solver::LRA_Solver() : num_vars(0), num_original_vars(0) {}

void LRA_Solver::addConstraint(int constraint_id, 
                               const std::vector<std::pair<double, int>>& lhs,
                               double rhs, 
                               const std::string& op) {
    Constraint c;
    c.id = constraint_id;
    c.lhs = lhs;
    c.rhs = rhs;
    c.op = op;
    constraints.push_back(c);
}

void LRA_Solver::clear() {
    constraints.clear();
    tableau.clear();
    rhs_column.clear();
    basis.clear();
    objective.clear();
    row_to_constraint.clear();
    num_vars = 0;
    num_original_vars = 0;
}

void LRA_Solver::buildTableau(const std::vector<std::pair<int, bool>>& active_constraints) {
    // Step 1: Collect active constraints and determine variable count
    // Map original variable IDs to their base column index (for x_pos)
    std::map<int, int> var_to_col;
    int num_unique_vars = 0;
    
    std::vector<std::pair<Constraint, bool>> active;
    for (const auto& ac : active_constraints) {
        for (const auto& c : constraints) {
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
    // Then add slack variables
    int num_rows = active.size();
    num_original_vars = num_unique_vars * 2;  // pos and neg for each variable
    num_vars = num_original_vars + num_rows;  // + slack vars
    
    // Initialize tableau
    tableau.assign(num_rows, std::vector<double>(num_vars, 0.0));
    rhs_column.assign(num_rows, EpsilonBound(0.0, 0));
    basis.assign(num_rows, -1);
    row_to_constraint.assign(num_rows, -1);
    
    // Step 2: Fill tableau - convert all to <= form with epsilon bounds
    for (int i = 0; i < num_rows; i++) {
        const Constraint& c = active[i].first;
        bool is_true = active[i].second;
        row_to_constraint[i] = c.id;
        
        // Determine RHS bound and coefficients based on operator and assignment
        // All constraints become: a·x + s = RHS where s >= 0
        EpsilonBound rhs_bound;
        std::vector<std::pair<double, int>> coeffs = c.lhs;
        double rhs_val = c.rhs;
        
        if (c.op == "<=") {
            if (is_true) {
                // a·x <= b → a·x + s = b with s >= 0
                // RHS: (b, 0)
                rhs_bound = EpsilonBound(rhs_val, 0);
            } else {
                // false on a·x <= b means a·x > b
                // This means b < a·x, so b - a·x < 0, or -a·x > -b
                // Convert to: (-a)·x + s = (-b) - ε (to make strict)
                // But we need s >= 0, so: (-a)·x - s = -b - ε where s >= 0
                // Actually: a·x - s = b + ε where s >= 0
                // No, let me think... a·x > b means we need a·x = b + δ where δ > 0
                // In tableau form with slack: -a·x + s = -b - ε where s >= 0
                for (auto& term : coeffs) {
                    term.first = -term.first;
                }
                rhs_bound = EpsilonBound(-rhs_val, -1);
            }
        } else if (c.op == ">=") {
            if (is_true) {
                // a·x >= b means b <= a·x
                // Convert to: -a·x + s = -b where s >= 0
                for (auto& term : coeffs) {
                    term.first = -term.first;
                }
                rhs_bound = EpsilonBound(-rhs_val, 0);
            } else {
                // false on a·x >= b means a·x < b
                // a·x + s = b - ε where s >= 0
                rhs_bound = EpsilonBound(rhs_val, -1);
            }
        }
        
        // Fill coefficient row: replace each x_i with (x_i_pos - x_i_neg)
        // For coefficient c on variable x_i: put +c in x_i_pos column, -c in x_i_neg column
        for (const auto& term : coeffs) {
            int base_col = var_to_col[term.second];
            int pos_col = base_col * 2;       // x_i_pos
            int neg_col = base_col * 2 + 1;   // x_i_neg
            
            tableau[i][pos_col] = term.first;   // +coefficient
            tableau[i][neg_col] = -term.first;  // -coefficient
        }
        
        // Add slack variable for this row (slack is basic)
        int slack_col = num_original_vars + i;
        tableau[i][slack_col] = 1.0;
        basis[i] = slack_col;
        rhs_column[i] = rhs_bound;
    }
}

bool LRA_Solver::phase1() {
    // Check if any RHS is negative (lexicographically < 0)
    std::vector<int> negative_rows;
    for (int i = 0; i < (int)rhs_column.size(); i++) {
        if (rhs_column[i] < EpsilonBound(0.0, 0)) {
            negative_rows.push_back(i);
        }
    }
    
    if (negative_rows.empty()) {
        return true;  // Already feasible
    }
    
    // Add artificial variables
    int num_artificials = negative_rows.size();
    int old_num_vars = num_vars;
    num_vars += num_artificials;
    
    // Extend tableau with artificial variable columns
    for (auto& row : tableau) {
        row.resize(num_vars, 0.0);
    }
    
    // Negate rows with negative RHS so artificials start non-negative
    for (int row_idx : negative_rows) {
        for (int col = 0; col < num_vars; col++) {
            tableau[row_idx][col] = -tableau[row_idx][col];
        }
        rhs_column[row_idx].q = -rhs_column[row_idx].q;
        rhs_column[row_idx].k = -rhs_column[row_idx].k;
    }
    
    // Set up artificial variables and Phase 1 objective
    objective.assign(num_vars, 0.0);
    for (int k = 0; k < num_artificials; k++) {
        int row = negative_rows[k];
        int art_col = old_num_vars + k;
        
        // Add artificial variable to this row
        tableau[row][art_col] = 1.0;
        
        // Make artificial variable basic (replace slack)
        basis[row] = art_col;
        
        // Phase 1 objective: minimize sum of artificial variables
        objective[art_col] = 1.0;
    }
    
    // Initialize objective row: eliminate basic artificial variables
    // by subtracting their rows from the objective
    for (int k = 0; k < num_artificials; k++) {
        int row = negative_rows[k];
        for (int col = 0; col < num_vars; col++) {
            objective[col] -= tableau[row][col];
        }
    }
    
    // Run simplex on Phase 1 problem
    int pivot_count = 0;
    int max_pivots = 1000 * (int)tableau.size();
    
    while (pivot_count < max_pivots) {
        int entering = selectEntering();
        if (entering == -1) {
            break;  // Optimal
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
    
    // Check if Phase 1 succeeded: all artificial variables must be zero
    // Since artificials are in the basis, check if any have non-zero RHS
    for (int k = 0; k < num_artificials; k++) {
        int art_col = old_num_vars + k;
        // Find which row has this artificial in basis
        for (int row = 0; row < (int)basis.size(); row++) {
            if (basis[row] == art_col) {
                // This artificial is still in basis - check if it's zero
                if (std::abs(rhs_column[row].q) > 1e-12 || std::abs(rhs_column[row].k) > 1e-12) {
                    return false;  // Artificial is non-zero, infeasible
                }
            }
        }
    }
    
    // Remove artificial variables from tableau
    num_vars = old_num_vars;
    for (auto& row : tableau) {
        row.resize(num_vars);
    }
    objective.clear();
    
    return true;
}

void LRA_Solver::pivot(int entering, int leaving_row) {
    double pivot_elem = tableau[leaving_row][entering];
    
    if (std::abs(pivot_elem) < 1e-12) {
        return;
    }
    
    // Divide pivot row by pivot element
    for (int col = 0; col < num_vars; col++) {
        tableau[leaving_row][col] /= pivot_elem;
    }
    rhs_column[leaving_row].q /= pivot_elem;
    rhs_column[leaving_row].k /= pivot_elem;
    
    // Update basis
    basis[leaving_row] = entering;
    
    // Eliminate entering variable from other rows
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
    
    // Eliminate from objective if present
    if (!objective.empty()) {
        double obj_factor = objective[entering];
        if (std::abs(obj_factor) > 1e-12) {
            for (int col = 0; col < num_vars; col++) {
                objective[col] -= obj_factor * tableau[leaving_row][col];
            }
        }
    }
}

int LRA_Solver::selectEntering() {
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

int LRA_Solver::selectLeaving(int entering) {
    int best_row = -1;
    double best_ratio = 1e100;
    
    for (int row = 0; row < (int)tableau.size(); row++) {
        double coef = tableau[row][entering];
        
        if (coef > 1e-12) {
            // Compute ratio using only q component
            double ratio = rhs_column[row].q / coef;
            
            if (ratio < best_ratio) {
                best_ratio = ratio;
                best_row = row;
            }
        }
    }
    
    return best_row;
}

int LRA_Solver::findConflictingConstraint() {
    // Find a row with negative RHS (infeasible)
    for (int row = 0; row < (int)rhs_column.size(); row++) {
        if (rhs_column[row] < EpsilonBound(0.0, 0)) {
            return row_to_constraint[row];
        }
    }
    
    // If Phase 1 failed, check which artificial is still in basis
    for (int row = 0; row < (int)basis.size(); row++) {
        if (basis[row] >= num_original_vars) {
            return row_to_constraint[row];
        }
    }
    
    // Fallback: return first active constraint
    if (!row_to_constraint.empty()) {
        return row_to_constraint[0];
    }
    
    return -1;
}

int LRA_Solver::check(const std::vector<std::pair<int, bool>>& active_constraints) {
    if (active_constraints.empty()) {
        return -1;  // Trivially satisfiable
    }
    
    // Build tableau from active constraints
    buildTableau(active_constraints);
    
    // Run Phase 1 to find feasible basis
    bool feasible = phase1();
    
    if (!feasible) {
        int conflict_id = findConflictingConstraint();
        return conflict_id;
    }
    
    return -1;
}
