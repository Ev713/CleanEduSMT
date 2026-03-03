#ifndef SMT_SOLVER_H
#define SMT_SOLVER_H

#include "common.h"
#include "Theories/Theory.h"
#include "SAT_Solver.h"
#include <fstream>
#include <sstream>
#include <random>
#include <ctime>

class SMT_Solver {
public:
    // Expose core components for UML/inspection (user requested)
    SAT_Solver sat_engine;
    Theory* theory_engine;
    /**
     * Represents a parsed formula in tree structure
     */
    struct ParsedFormula {
        std::string op;                          // Operator: "and", "or", "not", "="
        bool is_theory_atom;                     // True if this is a theory atom (=)
        std::vector<std::string> args;           // For theory atoms: the terms
        std::vector<ParsedFormula> subformulas;  // For boolean ops: nested formulas
        
        ParsedFormula() : is_theory_atom(false) {}
    };

private:
    std::map<int, std::string> atom_map;  // Maps var_id -> theory formula string
    std::map<std::string, int> atom_cache;  // Maps formula_string -> var_id (for reuse)
    int next_var_id;

    /**
     * Preprocess input: remove comments and normalize whitespace
     */
    std::string preprocessInput(const std::string& input);

    /**
     * Extract next token from string
     */
    std::string nextToken(const std::string& str, size_t& pos);

    /**
     * Recursively parse S-expression
     */
    ParsedFormula parseExpression(const std::string& str, size_t& pos);

    /**
     * Tseitin encoding: convert formula tree to CNF
     * Returns the literal representing the entire subformula
     */
    Literal tseitin(const ParsedFormula& formula);

    /**
     * Helper: get formula as string for caching theory atoms
     */
    std::string formulaToAtomString(const ParsedFormula& formula) const;

public:
    SMT_Solver(Theory* t);
    
    /**
     * Initialize from a string (for direct input or testing).
     */
    void initialize(const std::string& input);
    
    /**
     * Read and parse an SMT problem from a file.
     * File format: one formula per line, theory atoms embedded.
     */
    bool readFromFile(const std::string& filename);
    
    /**
     * Main solve routine - coordinates SAT and Theory solvers.
     */
    SolverResult solve();
};

#endif