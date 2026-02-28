#ifndef THEORY_H
#define THEORY_H

#include "common.h"

/**
 * Abstract Base Class for Theory Solvers.
 * This defines the 'DEDUCTION' component mentioned in the text.
 */
class Theory {
public:
    // Virtual destructor is required for proper memory cleanup in C++
    virtual ~Theory() {}

    /**
     * Adds a theory literal (an atom or its negation) to the current 
     * conjunctive fragment to be checked[cite: 163].
     */
    virtual void addLiteral(Literal lit) = 0;

    /**
     * The core decision procedure (DP_T).
     * Checks if the current conjunction of literals is T-satisfiable[cite: 17, 28].
     * Returns SATISFIABLE or UNSATISFIABLE[cite: 171].
     */
    virtual SolverResult check() = 0;

    /**
     * Explanation/Conflict Analysis.
     * If check() returns UNSATISFIABLE, this returns the 'unsatisfiable core'—
     * the minimal subset of literals that caused the conflict[cite: 365, 370].
     * This is used to build a 'strong lemma' or blocking clause[cite: 358, 363].
     */
    virtual std::vector<Literal> explain() = 0;

    /**
     * Resets the theory solver's internal state (e.g., clears the equality graph)
     * to prepare for a new assignment from the SAT solver[cite: 166].
     */
    virtual void reset() = 0;

    /**
     * Optional: Theory Propagation.
     * Returns literals that are T-implied by the current partial assignment[cite: 264, 328].
     * For example, if (x=y) and (y=z) are set, it might return (x=z)[cite: 332].
     */
    virtual std::vector<Literal> propagate() {
        return {}; // Default implementation returns nothing
    }

    /**
     * Parse a theory atom from a string representation.
     * Each theory knows how to parse its own formulas:
     * - Equality: "x1=x2", "!(x1=x2)"
     * - Linear: "2*x+3*y>=5", "x-y<10"
     * - Strings: "a+x+b=y+c+b"
     * Returns a TheoryAtom with a variable ID and the formula string.
     */
    virtual TheoryAtom parseAtom(const std::string& atom_str, int var_id) = 0;
};

#endif // THEORY_H