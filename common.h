#ifndef COMMON_H
#define COMMON_H

#include <vector>
#include <string>
#include <map>

/**
 * Represents a Boolean Literal.
 * In SAT, a literal is either a variable or its negation[cite: 140, 141].
 */
struct Literal {
    int var_id;     // The unique ID of the Boolean variable
    bool is_pos;    // True if the literal is positive (x), false if negative (!x)

    // Helper to negate a literal easily
    Literal operator!() const {
        return {var_id, !is_pos};
    }
};

/**
 * Represents a Theory Atom (e.g., "x1 = x2").
 * This maps the "opaque" Boolean variable used by the SAT solver 
 * to the actual logic used by the Theory solver[cite: 64, 65, 78].
 */
struct TheoryAtom {
    int var_id;
    std::string formula; // e.g., "x1=x2" or "2x+3y<5"
};

/**
 * The result of a solver invocation[cite: 171].
 */
enum class SolverResult {
    SATISFIABLE,
    UNSATISFIABLE,
    UNKNOWN
};

/**
 * A collection of literals that represents a path to a solution 
 * or a reason for a conflict[cite: 144, 147].
 */
using Assignment = std::vector<Literal>;

/**
 * A Clause is a disjunction of literals (L1 v L2 v ... v Ln).
 * These are added to the SAT solver to block invalid theory assignments[cite: 101, 199].
 */
using Clause = std::vector<Literal>;

#endif // COMMON_H