#ifndef THEORY_EQUALITY_H
#define THEORY_EQUALITY_H

#include "Theory.h"
#include <map>
#include <string>
#include <set>
#include <random>
#include <ctime>

/**
 * Theory of Equality with Uninterpreted Functions (EUF).
 * Uses Union-Find (with path compression) to maintain equivalence classes.
 * Example: (x1=x2) ∧ (x2=x3) ∧ ¬(x1=x3) is UNSAT.
 */
class TheoryEquality : public Theory {
private:
    // Union-Find data structure
    std::map<std::string, std::string> parent;  // Maps term to its parent
    std::map<std::string, int> rank;            // For union by rank
    
    // Current assignment of equality literals
    std::vector<Literal> current_literals;
    
    // Mapping from var_id to the equality it represents
    std::map<int, std::pair<std::string, std::string>> equality_map;  // var_id -> (term1, term2)
    std::map<int, bool> literal_values;  // var_id -> is_positive (true for equality, false for disequality)
    
    // For conflict explanation
    std::vector<Literal> conflict_core;

    /**
     * Union-Find operations
     */
    std::string find(const std::string& term);
    void unionSets(const std::string& term1, const std::string& term2);
    bool areEqual(const std::string& term1, const std::string& term2);

    /**
     * Parse an equality atom string like "x1=x2" or "a=b".
     * Returns the two terms involved.
     */
    std::pair<std::string, std::string> parseEqualityString(const std::string& formula);

public:
    TheoryEquality();
    ~TheoryEquality() override;

    void addLiteral(Literal lit) override;
    SolverResult check() override;
    std::vector<Literal> explain() override;
    void reset() override;
    
    /**
     * Parse an equality atom from string format.
     * Examples: "x1=x2", "!(a=b)"
     */
    TheoryAtom parseAtom(const std::string& atom_str, int var_id) override;

    /**
     * Register an equality for a given variable ID.
     * This is called during initialization to map boolean variables to equalities.
     */
    void registerEquality(int var_id, const std::string& term1, const std::string& term2);
    
    /**
     * Generate a random equality/inequality formula.
     */
    static std::string generateRandomFormula(const std::vector<std::string>& var_names, int num_equations, unsigned int seed = 0);
};

#endif // THEORY_EQUALITY_H