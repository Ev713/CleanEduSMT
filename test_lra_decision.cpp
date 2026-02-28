#include <iostream>
#include "Theories/LRA_Solver.h"

void testCase(const std::string& name, bool expected_sat) {
    std::cout << "\n======================================" << std::endl;
    std::cout << "TEST: " << name << std::endl;
    std::cout << "======================================" << std::endl;
}

int main() {
    std::cout << "======================================" << std::endl;
    std::cout << "  LRA Solver Decision Tests          " << std::endl;
    std::cout << "======================================" << std::endl;
    
    // Test 1: Simple satisfiable constraint
    // x1 >= 5 (with x1 = 5)
    {
        testCase("Simple SAT: x1 >= 5", true);
        LRA_Solver solver;
        solver.addConstraint(1, {{1.0, 1}}, 5.0, ">=");
        
        std::vector<std::pair<int, bool>> active = {{1, true}};
        int result = solver.check(active);
        
        std::cout << "Result: " << (result == -1 ? "SAT" : "UNSAT") << std::endl;
        std::cout << (result == -1 ? "✓ PASS" : "✗ FAIL") << std::endl;
    }
    
    // Test 2: Simple unsatisfiable - contradiction
    // x1 <= 5 AND x1 >= 10
    {
        testCase("Simple UNSAT: x1 <= 5 AND x1 >= 10", false);
        LRA_Solver solver;
        solver.addConstraint(1, {{1.0, 1}}, 5.0, "<=");
        solver.addConstraint(2, {{1.0, 1}}, 10.0, ">=");
        
        std::vector<std::pair<int, bool>> active = {{1, true}, {2, true}};
        int result = solver.check(active);
        
        std::cout << "Result: " << (result == -1 ? "SAT" : "UNSAT") << std::endl;
        std::cout << (result != -1 ? "✓ PASS" : "✗ FAIL") << std::endl;
    }
    
    // Test 3: Two variables satisfiable
    // x1 + x2 >= 10 with x1=5, x2=5
    {
        testCase("Two vars SAT: x1 + x2 >= 10", true);
        LRA_Solver solver;
        solver.addConstraint(1, {{1.0, 1}, {1.0, 2}}, 10.0, ">=");
        
        std::vector<std::pair<int, bool>> active = {{1, true}};
        int result = solver.check(active);
        
        std::cout << "Result: " << (result == -1 ? "SAT" : "UNSAT") << std::endl;
        std::cout << (result == -1 ? "✓ PASS" : "✗ FAIL") << std::endl;
    }
    
    // Test 4: Two variables satisfiable (with negative values)
    // x1 + x2 <= 5 AND x1 >= 10
    // Solution: x1 = 10, x2 = -5 satisfies both constraints
    {
        testCase("Two vars SAT: x1 + x2 <= 5 AND x1 >= 10", true);
        LRA_Solver solver;
        solver.addConstraint(1, {{1.0, 1}, {1.0, 2}}, 5.0, "<=");
        solver.addConstraint(2, {{1.0, 1}}, 10.0, ">=");
        
        std::vector<std::pair<int, bool>> active = {{1, true}, {2, true}};
        int result = solver.check(active);
        
        std::cout << "Result: " << (result == -1 ? "SAT" : "UNSAT") << std::endl;
        std::cout << (result == -1 ? "✓ PASS" : "✗ FAIL") << std::endl;
    }
    
    // Test 5: Strict inequality via negation
    // NOT(x1 <= 5) means x1 > 5, combined with x1 >= 6 should be SAT
    {
        testCase("Strict ineq SAT: NOT(x1 <= 5) AND x1 >= 6", true);
        LRA_Solver solver;
        solver.addConstraint(1, {{1.0, 1}}, 5.0, "<=");  // Will be negated
        solver.addConstraint(2, {{1.0, 1}}, 6.0, ">=");
        
        std::vector<std::pair<int, bool>> active = {{1, false}, {2, true}};
        int result = solver.check(active);
        
        std::cout << "Result: " << (result == -1 ? "SAT" : "UNSAT") << std::endl;
        std::cout << (result == -1 ? "✓ PASS" : "✗ FAIL") << std::endl;
    }
    
    // Test 6: Strict inequality causing UNSAT
    // NOT(x1 >= 5) means x1 < 5, combined with x1 >= 5 is UNSAT
    {
        testCase("Strict ineq UNSAT: NOT(x1 >= 5) AND x1 >= 5", false);
        LRA_Solver solver;
        solver.addConstraint(1, {{1.0, 1}}, 5.0, ">=");  // x1 >= 5
        
        std::vector<std::pair<int, bool>> active = {{1, false}, {1, true}};
        int result = solver.check(active);
        
        std::cout << "Result: " << (result == -1 ? "SAT" : "UNSAT") << std::endl;
        std::cout << (result != -1 ? "✓ PASS" : "✗ FAIL") << std::endl;
    }
    
    // Test 7: Complex satisfiable system
    // x1 + 2*x2 <= 10 AND x1 >= 2 AND x2 >= 1
    {
        testCase("Complex SAT: x1 + 2*x2 <= 10, x1 >= 2, x2 >= 1", true);
        LRA_Solver solver;
        solver.addConstraint(1, {{1.0, 1}, {2.0, 2}}, 10.0, "<=");
        solver.addConstraint(2, {{1.0, 1}}, 2.0, ">=");
        solver.addConstraint(3, {{1.0, 2}}, 1.0, ">=");
        
        std::vector<std::pair<int, bool>> active = {{1, true}, {2, true}, {3, true}};
        int result = solver.check(active);
        
        std::cout << "Result: " << (result == -1 ? "SAT" : "UNSAT") << std::endl;
        std::cout << (result == -1 ? "✓ PASS" : "✗ FAIL") << std::endl;
    }
    
    std::cout << "\n======================================" << std::endl;
    std::cout << "All LRA decision tests completed!" << std::endl;
    std::cout << "======================================" << std::endl;
    
    return 0;
}
