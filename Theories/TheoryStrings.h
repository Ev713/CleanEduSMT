#ifndef THEORY_STRINGS_H
#define THEORY_STRINGS_H

#include "Theory.h"
#include <vector>
#include <string>
#include <map>
#include <set>
#include <iostream>
#include <random>
#include <ctime>

/**
 * String Theory Solver for word equations.
 * Handles equations like "abc" + x + "d" = y + "e"
 * where + is concatenation, quoted strings are constants, and identifiers are variables.
 */
class TheoryStrings : public Theory {
public:
    /**
     * Represents a single term in a word equation.
     * Either a string constant (literal) or a string variable.
     */
    struct StringTerm {
        enum Type { CONSTANT, VARIABLE };
        
        Type type;
        std::string value;  // The constant string or variable name
        
        StringTerm(Type t, const std::string& v) : type(t), value(v) {}
        
        bool isConstant() const { return type == CONSTANT; }
        bool isVariable() const { return type == VARIABLE; }
    };
    
    /**
     * A Word is a concatenation sequence of StringTerms.
     * Example: "abc" · x · "d" is represented as [CONSTANT("abc"), VARIABLE("x"), CONSTANT("d")]
     */
    using Word = std::vector<StringTerm>;
    
    /**
     * A WordEquation represents an equation between two Words.
     * Contains the boolean variable ID it corresponds to and whether it's negated.
     */
    struct WordEquation {
        int var_id;         // Boolean variable ID from SAT solver
        bool is_negated;    // True if this represents the negation of the equation
        Word lhs;           // Left-hand side word
        Word rhs;           // Right-hand side word
        
        WordEquation() : var_id(-1), is_negated(false) {}
        WordEquation(int vid, bool neg, const Word& l, const Word& r) 
            : var_id(vid), is_negated(neg), lhs(l), rhs(r) {}
    };

    TheoryStrings();
    ~TheoryStrings() override;

    // Theory interface implementation
    void addLiteral(Literal lit) override;
    SolverResult check() override;
    std::vector<Literal> explain() override;
    void reset() override;
    std::vector<Literal> propagate() override;
    TheoryAtom parseAtom(const std::string& atom_str, int var_id) override;

    // String theory specific methods
    /**
     * Returns all currently active (asserted positive) word equations.
     * This is what the solver algorithm will operate on.
     */
    std::vector<WordEquation> getEquations() const;
    
    /**
     * Generate a random string equation formula.
     */
    static std::string generateRandomFormula(const std::vector<std::string>& var_names, int num_equations, int max_terms = 3, int max_len = 5, unsigned int seed = 0);
    
    /**
     * Debug method to print the current state of active equations.
     * Format: "abc" · x · "d" = y · "e"
     */
    void printState() const;

private:
    // Maps var_id to the parsed word equation
    std::map<int, WordEquation> registered_equations;
    
    // Currently active literals (what the SAT solver has assigned)
    std::vector<Literal> current_literals;
    
    // Conflict explanation (populated when check() returns UNSATISFIABLE)
    std::vector<Literal> conflict_core;
    
    // ===== Z3-str Algorithm State =====
    
    /**
     * Variable metadata for termination control (Figure 8 from paper)
     */
    struct VarMeta {
        std::string original;       // VAR(x): original variable this was split from
        std::string split_inducer;  // Variable that caused the split
        
        VarMeta() : original(""), split_inducer("") {}
        VarMeta(const std::string& orig, const std::string& inducer) 
            : original(orig), split_inducer(inducer) {}
    };
    
    std::map<std::string, VarMeta> var_meta;
    
    // Union-find for equivalence classes
    std::map<std::string, std::string> uf_parent;
    
    // Work queue for reduction
    std::vector<WordEquation> worklist;
    
    // Solved variables (variable -> concrete string value)
    std::map<std::string, std::string> solved_vars;
    
    // Free variables (no constraints)
    std::set<std::string> free_vars;
    
    // Fresh variable counter
    int fresh_counter;
    
    // ===== Z3-str Algorithm Functions =====
    
    enum ReductionResult { CONFLICT, PROGRESS, DONE };
    
    /**
     * Main reduction loop - processes worklist until empty or conflict
     */
    SolverResult reduce_all();
    
    /**
     * Apply reduction rules to a single equation
     */
    ReductionResult reduce(Word lhs, Word rhs);
    
    /**
     * Generate all split options for a word (Figure 6 from paper)
     */
    struct SplitOption {
        Word head;          // Left part (Yh)
        Word tail;          // Right part (Yt)
        WordEquation constraint;  // Additional constraint (e.g., y1·y2 = y)
        
        SplitOption(const Word& h, const Word& t, const WordEquation& c)
            : head(h), tail(t), constraint(c) {}
    };
    
    std::vector<SplitOption> split(const Word& w);
    std::vector<SplitOption> recSplit(const Word& left, const Word& right);
    
    /**
     * Termination guard - checks if split is admissible (Figure 8)
     */
    bool admissible(const std::string& x_var, const Word& yh);
    
    /**
     * Create a fresh variable split from y
     */
    std::string freshVar(const std::string& y, const std::string& inducer);
    
    /**
     * Propagate concrete assignment through worklist
     */
    void propagateConcretization(const std::string& var, const std::string& value);
    
    /**
     * Identify variables with no remaining constraints
     */
    void identifyFreeVars();
    
    /**
     * Assign empty string to free variables
     */
    void assignFreeVars();
    
    /**
     * Union-find operations
     */
    std::string uf_find(const std::string& key);
    void uf_union(const std::string& a, const std::string& b);
    
    // ===== Helper Functions =====
    
    /**
     * Flatten consecutive constants in a word
     */
    Word flatten(const Word& w);
    
    /**
     * Generate canonical string key for union-find
     */
    std::string wordKey(const Word& w) const;
    
    /**
     * Evaluate a word given variable assignments
     */
    std::string evaluateWord(const Word& w, const std::map<std::string, std::string>& assignments) const;
    
    /**
     * Substitute a variable with a word in another word
     */
    Word substituteVar(const Word& w, const std::string& var, const Word& replacement);
    
    /**
     * Create words from constants or variables
     */
    Word wordFromConstant(const std::string& s);
    Word wordFromVariable(const std::string& v);
    
    /**
     * Concatenate two words
     */
    Word concat(const Word& a, const Word& b);
    
    /**
     * Check if word is empty
     */
    bool wordIsEmpty(const Word& w) const;
    
    /**
     * Check if word is a single variable
     */
    bool wordIsSingleVar(const Word& w, std::string& varname) const;
    
    /**
     * Check if word is a single constant
     */
    bool wordIsSingleConst(const Word& w, std::string& constval) const;
    
    /**
     * Find common prefix of two strings
     */
    std::string commonPrefix(const std::string& s1, const std::string& s2) const;
    
    /**
     * Find common suffix of two strings
     */
    std::string commonSuffix(const std::string& s1, const std::string& s2) const;
    
    /**
     * Parse a word equation string like "abc"+x+"d"=y+"e"
     * Returns the pair of Words (lhs, rhs)
     */
    std::pair<Word, Word> parseWordEquation(const std::string& equation_str);
    
    /**
     * Parse one side of an equation (a word/concatenation).
     * Handles quoted constants and unquoted variable identifiers separated by +
     */
    Word parseWord(const std::string& word_str);
    
    /**
     * Helper to print a single word in readable format.
     */
    std::string wordToString(const Word& word) const;
};

#endif // THEORY_STRINGS_H