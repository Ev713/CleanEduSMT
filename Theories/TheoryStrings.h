#ifndef THEORY_STRINGS_H
#define THEORY_STRINGS_H

#include "Theory.h"
#include <map>
#include <vector>
#include <string>

/**
 * Theory of String Concatenation and Equality.
 * Handles string constraints like "a+x+b = y+c+b" where + is concatenation.
 * This is a simplified version - full string theory is very complex.
 */
class TheoryStrings : public Theory {
private:
    // Represents a string term: either a constant "abc" or a variable x
    struct StringTerm {
        bool is_constant;
        std::string value;  // The constant value or variable name
    };

    // Represents a concatenation: t1 + t2 + ... + tn
    using StringExpr = std::vector<StringTerm>;

    // Represents an equality constraint: lhs = rhs
    struct StringEquality {
        StringExpr lhs;
        StringExpr rhs;
        int var_id;
        bool is_negated;
    };

    std::vector<StringEquality> equalities;
    std::vector<Literal> current_literals;
    std::vector<Literal> conflict_core;

    // Variable assignments (partial solution)
    std::map<std::string, std::string> var_assignments;

    /**
     * Parse a string expression like "a+x+b" into a list of terms.
     */
    StringExpr parseStringExpr(const std::string& expr);

    /**
     * Parse a string equality like "a+x+b=y+c+b".
     */
    StringEquality parseStringEquality(const std::string& formula);

    /**
     * Check if the current set of string equalities is satisfiable.
     * This is a simplified solver - may return UNKNOWN for complex cases.
     */
    bool checkStringEqualities();

    /**
     * Try to solve for string variables using equality constraints.
     */
    bool solveVariables();

    /**
     * Verify a candidate solution.
     */
    bool verifySolution();

public:
    TheoryStrings();
    ~TheoryStrings() override;

    void addLiteral(Literal lit) override;
    SolverResult check() override;
    std::vector<Literal> explain() override;
    void reset() override;
    
    /**
     * Parse a string constraint atom from string.
     * Examples: "a+x+b=y+c+b", "x+y=z"
     */
    TheoryAtom parseAtom(const std::string& atom_str, int var_id) override;

    /**
     * Register a string equality for a boolean variable.
     */
    void registerEquality(int var_id, const StringEquality& equality);
};

#endif // THEORY_STRINGS_H