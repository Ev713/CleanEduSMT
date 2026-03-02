#ifndef THEORY_LINEAR_H
#define THEORY_LINEAR_H

#include "Theory.h"
#include "LRA_Solver.h"
#include <map>
#include <vector>
#include <string>
#include <random>
#include <ctime>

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
    
    LRA_Solver lra_solver;  // Simplex-based constraint solver

    /**
     * Simplex tableau for checking feasibility
     */
    struct SimplexTableau {
        std::map<std::string, std::map<std::string, double>> matrix;  // Variable -> (slack_var -> coefficient)
        std::map<std::string, double> solution;                        // Current values
    };

    SimplexTableau tableau;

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
     * Build and solve the simplex tableau.
     */
    bool checkFeasibility();

    /**
     * Extract conflict explanation when infeasible.
     */
    void computeConflict();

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
    
    /**
     * Generate a random linear constraint formula.
     */
    static std::string generateRandomFormula(const std::vector<std::string>& var_names, int num_constraints, int max_terms = 3, int max_coeff = 10, unsigned int seed = 0);
};

#endif // THEORY_LINEAR_H