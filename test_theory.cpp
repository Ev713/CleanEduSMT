#include <iostream>
#include <string>
#include "Theories/TheoryEquality.h"

void printTestHeader(const std::string& testName) {
    std::cout << "\n" << std::string(60, '=') << std::endl;
    std::cout << "TEST: " << testName << std::endl;
    std::cout << std::string(60, '=') << std::endl;
}

void printResult(SolverResult result) {
    std::cout << "\n>>> RESULT: ";
    if (result == SolverResult::SATISFIABLE) {
        std::cout << "SATISFIABLE ✓" << std::endl;
    } else if (result == SolverResult::UNSATISFIABLE) {
        std::cout << "UNSATISFIABLE ✗" << std::endl;
    } else {
        std::cout << "UNKNOWN" << std::endl;
    }
}

int main() {
    std::cout << "======================================" << std::endl;
    std::cout << "  Equality Theory Decision Procedure  " << std::endl;
    std::cout << "  Connected Components (Union-Find)   " << std::endl;
    std::cout << "======================================" << std::endl;

    // TEST 1: Basic transitivity violation (UNSAT)
    // x1=x2, x2=x3, NOT(x1=x3)
    {
        printTestHeader("Basic Transitivity Violation");
        std::cout << "Formula: x1=x2 AND x2=x3 AND NOT(x1=x3)" << std::endl;
        std::cout << "Expected: UNSATISFIABLE (transitivity violated)" << std::endl;
        
        TheoryEquality theory;
        
        // Register equalities with variable IDs
        theory.registerEquality(1, "x1", "x2");
        theory.registerEquality(2, "x2", "x3");
        theory.registerEquality(3, "x1", "x3");
        
        // Add positive literals: x1=x2 (var 1), x2=x3 (var 2)
        theory.addLiteral({1, true});   // x1=x2 is true
        theory.addLiteral({2, true});   // x2=x3 is true
        theory.addLiteral({3, false});  // x1=x3 is false (NOT)
        
        SolverResult result = theory.check();
        printResult(result);
        
        if (result == SolverResult::UNSATISFIABLE) {
            std::cout << "Conflict explanation: ";
            auto conflict = theory.explain();
            for (const auto& lit : conflict) {
                std::cout << "var" << lit.var_id << (lit.is_pos ? "+" : "-") << " ";
            }
            std::cout << std::endl;
        }
    }

    // TEST 2: Satisfiable case with consistent equalities
    // x1=x2, x2=x3, x1=x3
    {
        printTestHeader("Consistent Transitivity");
        std::cout << "Formula: x1=x2 AND x2=x3 AND x1=x3" << std::endl;
        std::cout << "Expected: SATISFIABLE (all consistent)" << std::endl;
        
        TheoryEquality theory;
        
        theory.registerEquality(1, "x1", "x2");
        theory.registerEquality(2, "x2", "x3");
        theory.registerEquality(3, "x1", "x3");
        
        theory.addLiteral({1, true});   // x1=x2
        theory.addLiteral({2, true});   // x2=x3
        theory.addLiteral({3, true});   // x1=x3
        
        SolverResult result = theory.check();
        printResult(result);
    }

    // TEST 3: Disjoint sets (SAT)
    // x1=x2, x3=x4, NOT(x1=x3)
    {
        printTestHeader("Disjoint Equivalence Classes");
        std::cout << "Formula: x1=x2 AND x3=x4 AND NOT(x1=x3)" << std::endl;
        std::cout << "Expected: SATISFIABLE (two separate classes)" << std::endl;
        
        TheoryEquality theory;
        
        theory.registerEquality(1, "x1", "x2");
        theory.registerEquality(2, "x3", "x4");
        theory.registerEquality(3, "x1", "x3");
        
        theory.addLiteral({1, true});   // x1=x2
        theory.addLiteral({2, true});   // x3=x4
        theory.addLiteral({3, false});  // NOT(x1=x3)
        
        SolverResult result = theory.check();
        printResult(result);
    }

    // TEST 4: Direct contradiction (UNSAT)
    // x1=x2, NOT(x1=x2)
    {
        printTestHeader("Direct Contradiction");
        std::cout << "Formula: x1=x2 AND NOT(x1=x2)" << std::endl;
        std::cout << "Expected: UNSATISFIABLE (direct conflict)" << std::endl;
        
        TheoryEquality theory;
        
        theory.registerEquality(1, "x1", "x2");
        
        theory.addLiteral({1, true});   // x1=x2
        theory.addLiteral({1, false});  // NOT(x1=x2) - same var, opposite polarity
        
        SolverResult result = theory.check();
        printResult(result);
    }

    // TEST 5: Long chain (UNSAT)
    // x1=x2, x2=x3, x3=x4, x4=x5, NOT(x1=x5)
    {
        printTestHeader("Long Equivalence Chain");
        std::cout << "Formula: x1=x2 AND x2=x3 AND x3=x4 AND x4=x5 AND NOT(x1=x5)" << std::endl;
        std::cout << "Expected: UNSATISFIABLE (chain connects x1 to x5)" << std::endl;
        
        TheoryEquality theory;
        
        theory.registerEquality(1, "x1", "x2");
        theory.registerEquality(2, "x2", "x3");
        theory.registerEquality(3, "x3", "x4");
        theory.registerEquality(4, "x4", "x5");
        theory.registerEquality(5, "x1", "x5");
        
        theory.addLiteral({1, true});   // x1=x2
        theory.addLiteral({2, true});   // x2=x3
        theory.addLiteral({3, true});   // x3=x4
        theory.addLiteral({4, true});   // x4=x5
        theory.addLiteral({5, false});  // NOT(x1=x5)
        
        SolverResult result = theory.check();
        printResult(result);
        
        if (result == SolverResult::UNSATISFIABLE) {
            std::cout << "Conflict explanation: ";
            auto conflict = theory.explain();
            for (const auto& lit : conflict) {
                std::cout << "var" << lit.var_id << (lit.is_pos ? "+" : "-") << " ";
            }
            std::cout << std::endl;
        }
    }

    // TEST 6: Complex with multiple components (SAT)
    // x1=x2, x3=x4, x5=x6, NOT(x1=x3), NOT(x1=x5), NOT(x3=x5)
    {
        printTestHeader("Multiple Disjoint Classes");
        std::cout << "Formula: x1=x2 AND x3=x4 AND x5=x6 AND NOT(x1=x3) AND NOT(x1=x5) AND NOT(x3=x5)" << std::endl;
        std::cout << "Expected: SATISFIABLE (three separate classes)" << std::endl;
        
        TheoryEquality theory;
        
        theory.registerEquality(1, "x1", "x2");
        theory.registerEquality(2, "x3", "x4");
        theory.registerEquality(3, "x5", "x6");
        theory.registerEquality(4, "x1", "x3");
        theory.registerEquality(5, "x1", "x5");
        theory.registerEquality(6, "x3", "x5");
        
        theory.addLiteral({1, true});   // x1=x2
        theory.addLiteral({2, true});   // x3=x4
        theory.addLiteral({3, true});   // x5=x6
        theory.addLiteral({4, false});  // NOT(x1=x3)
        theory.addLiteral({5, false});  // NOT(x1=x5)
        theory.addLiteral({6, false});  // NOT(x3=x5)
        
        SolverResult result = theory.check();
        printResult(result);
    }

    // TEST 7: Only disequalities (SAT)
    // NOT(x1=x2), NOT(x2=x3), NOT(x1=x3)
    {
        printTestHeader("Only Disequalities");
        std::cout << "Formula: NOT(x1=x2) AND NOT(x2=x3) AND NOT(x1=x3)" << std::endl;
        std::cout << "Expected: SATISFIABLE (all in different singleton classes)" << std::endl;
        
        TheoryEquality theory;
        
        theory.registerEquality(1, "x1", "x2");
        theory.registerEquality(2, "x2", "x3");
        theory.registerEquality(3, "x1", "x3");
        
        theory.addLiteral({1, false});  // NOT(x1=x2)
        theory.addLiteral({2, false});  // NOT(x2=x3)
        theory.addLiteral({3, false});  // NOT(x1=x3)
        
        SolverResult result = theory.check();
        printResult(result);
    }

    std::cout << "\n" << std::string(60, '=') << std::endl;
    std::cout << "All theory tests completed!" << std::endl;
    std::cout << std::string(60, '=') << std::endl;

    return 0;
}
