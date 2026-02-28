#pragma once

#include <vector>
#include <string>
#include <cmath>

/**
 * Epsilon Bound representation: value = q + k·ε
 * where ε is a symbolic positive infinitesimal.
 * Uses lexicographic ordering for comparisons.
 */
struct EpsilonBound {
    double q;  // rational part
    double k;  // epsilon coefficient (typically 0, 1, or -1)
    
    EpsilonBound(double q_ = 0.0, double k_ = 0) : q(q_), k(k_) {}
    
    bool operator<(const EpsilonBound& o) const {
        if (std::abs(q - o.q) > 1e-12) return q < o.q;
        return k < o.k;
    }
    
    bool operator<=(const EpsilonBound& o) const { 
        return !(o < *this); 
    }
    
    bool operator==(const EpsilonBound& o) const { 
        return !(*this < o) && !(o < *this); 
    }
};

/**
 * Linear Real Arithmetic Solver using Simplex algorithm.
 * Supports <= and >= constraints with epsilon representation for strict inequalities.
 */
class LRA_Solver {
public:
    LRA_Solver();
    
    /**
     * Add a constraint to the solver.
     * constraint_id: SAT Boolean variable ID for this constraint
     * lhs: list of (coefficient, var_id) pairs
     * rhs: bound value
     * op: either "<=" or ">="
     */
    void addConstraint(int constraint_id, 
                      const std::vector<std::pair<double, int>>& lhs,
                      double rhs, 
                      const std::string& op);
    
    /**
     * Check satisfiability of active constraints.
     * active_constraints: list of (constraint_id, is_true) from SAT assignment
     * Returns -1 if satisfiable, or constraint_id to flip if unsatisfiable
     */
    int check(const std::vector<std::pair<int, bool>>& active_constraints);
    
    /**
     * Clear all constraints
     */
    void clear();

private:
    struct Constraint {
        int id;
        std::vector<std::pair<double, int>> lhs;  // (coefficient, var_id)
        double rhs;
        std::string op;  // "<=" or ">="
    };
    
    std::vector<Constraint> constraints;
    
    // Tableau components
    std::vector<std::vector<double>> tableau;  // Coefficient matrix
    std::vector<EpsilonBound> rhs_column;      // RHS bounds
    std::vector<int> basis;                     // Basic variable in each row
    std::vector<double> objective;              // Objective function coefficients
    int num_vars;                               // Total number of variables
    int num_original_vars;                      // Original problem variables
    
    // Constraint tracking
    std::vector<int> row_to_constraint;         // Maps row to original constraint_id
    
    /**
     * Build the initial tableau from active constraints
     */
    void buildTableau(const std::vector<std::pair<int, bool>>& active_constraints);
    
    /**
     * Phase 1: Find a feasible basis using artificial variables
     * Returns true if feasible basis found, false otherwise
     */
    bool phase1();
    
    /**
     * Pivot operation: swap entering and leaving variables
     */
    void pivot(int entering, int leaving_row);
    
    /**
     * Select entering variable (most negative objective coefficient)
     * Returns -1 if optimal
     */
    int selectEntering();
    
    /**
     * Select leaving variable using minimum ratio test
     * Returns -1 if unbounded
     */
    int selectLeaving(int entering);
    
    /**
     * Find the constraint that caused infeasibility
     */
    int findConflictingConstraint();
};
