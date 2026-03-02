#ifndef THEORY_LINEAR_H
#define THEORY_LINEAR_H

#include "Theory.h"
#include <map>
#include <vector>
#include <string>
#include <cmath>

/**
 * Epsilon Bound representation: value = q + k*epsilon
 * where epsilon is a symbolic positive infinitesimal.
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
 * Theory of Linear Integer/Real Arithmetic.
 * Uses Simplex algorithm to check satisfiability of linear inequalities.
 * Example: (x1+x2≥5) ∧ (x1≤2) ∧ (x2≤2) is UNSAT.
 */
class TheoryLinear : public Theory {
private:
    // Represents a linear constraint: a1*x1 + a2*x2 + ... + an*xn ≥ b (or ≤, =, etc.)
    struct Constraint {
        std::map<std::string, double> coefficients;  // variable -> coefficient
        double constant;                              // right-hand side
        std::string op;                               // "<", "<=", "=", ">=", ">"
        int var_id;                                   // The boolean variable representing this constraint
        bool is_negated;                              // If the literal is negated
    };

    std::vector<Constraint> constraints;
    std::vector<Literal> current_literals;
    std::vector<Literal> conflict_core;
    
    // LRA Simplex solver components (inlined from LRA_Solver)
    struct LRAConstraint {
        int id;
        std::vector<std::pair<double, int>> lhs;  // (coefficient, var_id)
        double rhs;
        std::string op;  // "<=", ">=", "<", ">", "=", "!="
    };
    
    std::vector<LRAConstraint> lra_constraints;
    
    // Tableau components
    std::vector<std::vector<double>> tableau;  // Coefficient matrix
    std::vector<EpsilonBound> rhs_column;      // RHS bounds
    std::vector<int> basis;                     // Basic variable in each row
    std::vector<double> objective;              // Objective function coefficients
    int num_vars;                               // Total number of variables
    int num_original_vars;                      // Original problem variables
    std::vector<int> row_to_constraint;         // Maps row to original constraint_id

    /**
     * Parse a linear inequality like "2*x+3*y>=5" or "x-y<10".
     */
    Constraint parseConstraintString(const std::string& formula);

    /**
     * Helper to parse a linear expression like "5x1+3x2-7".
     */
    void parseLinearExpression(const std::string& expr, 
                               std::map<std::string, double>& coefficients,
                               double& constant,
                               double sign);

    /**
     * LRA Simplex algorithm methods (inlined from LRA_Solver)
     */
    void addLRAConstraint(int constraint_id, 
                          const std::vector<std::pair<double, int>>& lhs,
                          double rhs, 
                          const std::string& op);
    void clearLRA();
    int checkLRA(const std::vector<std::pair<int, bool>>& active_constraints);
    void buildTableau(const std::vector<std::pair<int, bool>>& active_constraints);
    bool phase1();
    void pivot(int entering, int leaving_row);
    int selectEntering();
    int selectLeaving(int entering);
    int findConflictingConstraint();

public:
    TheoryLinear();
    ~TheoryLinear() override;

    void addLiteral(Literal lit) override;
    SolverResult check() override;
    std::vector<Literal> explain() override;
    void reset() override;
    std::vector<Literal> propagate() override;
    
    /**
     * Parse a linear constraint atom from string.
     * Examples: "5x1+3x2>5x3+1", "x1-2x2<=7"
     */
    TheoryAtom parseAtom(const std::string& atom_str, int var_id) override;

    /**
     * Register a linear constraint for a boolean variable.
     */
    void registerConstraint(int var_id, const Constraint& constraint);
};

#endif // THEORY_LINEAR_H