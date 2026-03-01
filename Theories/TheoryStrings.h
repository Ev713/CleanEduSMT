#ifndef THEORY_STRINGS_H
#define THEORY_STRINGS_H

#include "Theory.h"
#include <vector>
#include <string>
#include <map>
#include <iostream>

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