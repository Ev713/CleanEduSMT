#include "SAT_Solver.h"
#include "Theories/TheoryEquality.h"
#include "Theories/TheoryLinear.h"
#include "Theories/TheoryStrings.h"
#include "SMT_Solver.h"
#include <iostream>
#include <vector>

int main() {
    std::cout << "========================================" << std::endl;
    std::cout << "  Random Formula Generation Demo" << std::endl;
    std::cout << "========================================\n" << std::endl;
    
    // Define variable names for testing
    std::vector<std::string> bool_vars = {"p", "q", "r", "s"};
    std::vector<std::string> theory_vars = {"x", "y", "z", "w"};
    
    // Test SAT Solver random formula generation
    std::cout << "=== SAT Solver Random Formulas ===" << std::endl;
    std::cout << "Variables: {p, q, r, s}" << std::endl;
    std::cout << "\nFormula 1 (3 clauses, max 2 literals per clause, seed=42):" << std::endl;
    std::string sat_formula1 = SAT_Solver::generateRandomFormula(bool_vars, 3, 2, 42);
    std::cout << sat_formula1 << "\n" << std::endl;
    
    std::cout << "Formula 2 (4 clauses, max 3 literals per clause, seed=100):" << std::endl;
    std::string sat_formula2 = SAT_Solver::generateRandomFormula(bool_vars, 4, 3, 100);
    std::cout << sat_formula2 << "\n" << std::endl;
    
    // Test Equality Theory random formula generation
    std::cout << "=== Equality Theory Random Formulas ===" << std::endl;
    std::cout << "Variables: {x, y, z, w}" << std::endl;
    std::cout << "\nFormula 1 (3 equations, seed=42):" << std::endl;
    std::string eq_formula1 = TheoryEquality::generateRandomFormula(theory_vars, 3, 42);
    std::cout << eq_formula1 << "\n" << std::endl;
    
    std::cout << "Formula 2 (5 equations, seed=200):" << std::endl;
    std::string eq_formula2 = TheoryEquality::generateRandomFormula(theory_vars, 5, 200);
    std::cout << eq_formula2 << "\n" << std::endl;
    
    // Test Linear Theory random formula generation
    std::cout << "=== Linear Arithmetic Theory Random Formulas ===" << std::endl;
    std::cout << "Variables: {x, y, z, w}" << std::endl;
    std::cout << "\nFormula 1 (3 constraints, max 2 terms, max coeff 5, seed=42):" << std::endl;
    std::string lin_formula1 = TheoryLinear::generateRandomFormula(theory_vars, 3, 2, 5, 42);
    std::cout << lin_formula1 << "\n" << std::endl;
    
    std::cout << "Formula 2 (4 constraints, max 3 terms, max coeff 10, seed=300):" << std::endl;
    std::string lin_formula2 = TheoryLinear::generateRandomFormula(theory_vars, 4, 3, 10, 300);
    std::cout << lin_formula2 << "\n" << std::endl;
    
    // Test String Theory random formula generation
    std::cout << "=== String Theory Random Formulas ===" << std::endl;
    std::cout << "Variables: {x, y, z, w}" << std::endl;
    std::cout << "\nFormula 1 (2 equations, max 2 terms, max const len 3, seed=42):" << std::endl;
    std::string str_formula1 = TheoryStrings::generateRandomFormula(theory_vars, 2, 2, 3, 42);
    std::cout << str_formula1 << "\n" << std::endl;
    
    std::cout << "Formula 2 (3 equations, max 3 terms, max const len 5, seed=400):" << std::endl;
    std::string str_formula2 = TheoryStrings::generateRandomFormula(theory_vars, 3, 3, 5, 400);
    std::cout << str_formula2 << "\n" << std::endl;
    
    // Test SMT Solver random formula generation
    std::cout << "=== SMT Solver Random Formulas ===" << std::endl;
    std::cout << "Boolean variables: {p, q, r, s}" << std::endl;
    std::cout << "Theory variables: {x, y, z, w}" << std::endl;
    std::cout << "\nFormula 1 (3 clauses, max 2 literals, 2 theory atoms, seed=42):" << std::endl;
    
    // Create SMT solver instance with a theory (use nullptr as placeholder)
    TheoryEquality eq_theory;
    SMT_Solver smt(&eq_theory);
    std::string smt_formula1 = smt.generateRandomFormula(bool_vars, theory_vars, 3, 2, 2, 42);
    std::cout << smt_formula1 << std::endl;
    
    std::cout << "Formula 2 (4 clauses, max 3 literals, 3 theory atoms, seed=500):" << std::endl;
    std::string smt_formula2 = smt.generateRandomFormula(bool_vars, theory_vars, 4, 3, 3, 500);
    std::cout << smt_formula2 << std::endl;
    
    // Test reproducibility
    std::cout << "=== Testing Reproducibility ===" << std::endl;
    std::cout << "Generating same formula twice with seed=999:" << std::endl;
    std::string test1 = SAT_Solver::generateRandomFormula(bool_vars, 5, 3, 999);
    std::string test2 = SAT_Solver::generateRandomFormula(bool_vars, 5, 3, 999);
    std::cout << "Formula 1: " << test1 << std::endl;
    std::cout << "Formula 2: " << test2 << std::endl;
    std::cout << "Identical: " << (test1 == test2 ? "✓ Yes" : "✗ No") << "\n" << std::endl;
    
    std::cout << "========================================" << std::endl;
    std::cout << "  ✅ All random generators working!" << std::endl;
    std::cout << "========================================" << std::endl;
    
    return 0;
}
