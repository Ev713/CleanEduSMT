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
    SAT_Solver sat_engine;
    Theory* theory_engine;
    std::map<int, std::string> atom_map;  // Maps var_id -> theory formula string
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
     * Convert parsed formula to CNF and register theory atoms
     */
    void processFormula(const ParsedFormula& formula, std::vector<Clause>& cnf_clauses);

    /**
     * Helper to print formula structure (for debugging)
     */
    std::string formulaToString(const ParsedFormula& formula, int indent = 0) const;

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

    /**
     * Parse input and print the formula structure (for testing)
     */
    void parseAndPrint(const std::string& input);
    
    /**
     * Generate a random SMT formula combining boolean and theory constraints.
     */
    std::string generateRandomFormula(const std::vector<std::string>& bool_vars, const std::vector<std::string>& theory_vars, int num_clauses, int max_clause_size, int num_theory_atoms, unsigned int seed = 0);
};

#endif