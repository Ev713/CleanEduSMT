#include <iostream>
#include "SAT_Solver.h"

void printTestHeader(const std::string& testName) {
    std::cout << "\n" << std::string(60, '=') << std::endl;
    std::cout << "TEST: " << testName << std::endl;
    std::cout << std::string(60, '=') << std::endl;
}

void printResult(SolverResult result, const std::string& expected) {
    std::cout << "\n>>> RESULT: ";
    if (result == SolverResult::SATISFIABLE) {
        std::cout << "SATISFIABLE";
    } else if (result == SolverResult::UNSATISFIABLE) {
        std::cout << "UNSATISFIABLE";
    } else {
        std::cout << "UNKNOWN";
    }
    std::cout << " | Expected: " << expected << std::endl;
}

int main() {
    std::cout << "======================================" << std::endl;
    std::cout << "      SAT Solver CDCL Tests           " << std::endl;
    std::cout << "======================================" << std::endl;

    // TEST 1: Simple SAT
    // (x1) - single positive literal
    {
        printTestHeader("Single Positive Literal");
        std::cout << "Formula: (x1)" << std::endl;
        
        SAT_Solver solver;
        solver.setNumVars(1);
        solver.addClause({{1, true}});  // x1
        
        SolverResult result = solver.solve();
        printResult(result, "SAT");
        
        if (result == SolverResult::SATISFIABLE) {
            Assignment assignment = solver.getAssignment();
            std::cout << "Assignment: ";
            for (const auto& lit : assignment) {
                std::cout << "x" << lit.var_id << "=" << (lit.is_pos ? "T" : "F") << " ";
            }
            std::cout << std::endl;
        }
    }

    // TEST 2: Simple UNSAT
    // (x1) AND (!x1)
    {
        printTestHeader("Direct Contradiction");
        std::cout << "Formula: (x1) AND (!x1)" << std::endl;
        
        SAT_Solver solver;
        solver.setNumVars(1);
        solver.addClause({{1, true}});   // x1
        solver.addClause({{1, false}});  // !x1
        
        SolverResult result = solver.solve();
        printResult(result, "UNSAT");
    }

    // TEST 3: Unit propagation
    // (x1 OR x2) AND (!x1) -> should propagate x2 = true
    {
        printTestHeader("Unit Propagation");
        std::cout << "Formula: (x1 OR x2) AND (!x1)" << std::endl;
        
        SAT_Solver solver;
        solver.setNumVars(2);
        solver.addClause({{1, true}, {2, true}});   // x1 OR x2
        solver.addClause({{1, false}});             // !x1
        
        SolverResult result = solver.solve();
        printResult(result, "SAT (x1=F, x2=T)");
        
        if (result == SolverResult::SATISFIABLE) {
            Assignment assignment = solver.getAssignment();
            std::cout << "Assignment: ";
            for (const auto& lit : assignment) {
                std::cout << "x" << lit.var_id << "=" << (lit.is_pos ? "T" : "F") << " ";
            }
            std::cout << std::endl;
        }
    }

    // TEST 4: 2-SAT satisfiable
    // (x1 OR x2) AND (!x1 OR x3) AND (!x2 OR !x3)
    {
        printTestHeader("2-SAT Satisfiable");
        std::cout << "Formula: (x1 OR x2) AND (!x1 OR x3) AND (!x2 OR !x3)" << std::endl;
        
        SAT_Solver solver;
        solver.setNumVars(3);
        solver.addClause({{1, true}, {2, true}});      // x1 OR x2
        solver.addClause({{1, false}, {3, true}});     // !x1 OR x3
        solver.addClause({{2, false}, {3, false}});    // !x2 OR !x3
        
        SolverResult result = solver.solve();
        printResult(result, "SAT");
        
        if (result == SolverResult::SATISFIABLE) {
            Assignment assignment = solver.getAssignment();
            std::cout << "Assignment: ";
            for (const auto& lit : assignment) {
                std::cout << "x" << lit.var_id << "=" << (lit.is_pos ? "T" : "F") << " ";
            }
            std::cout << std::endl;
        }
    }

    // TEST 5: 3-SAT unsatisfiable
    // (x1 OR x2 OR x3) AND (!x1 OR !x2) AND (!x1 OR !x3) AND (!x2 OR !x3)
    {
        printTestHeader("3-SAT Unsatisfiable");
        std::cout << "Formula: (x1 OR x2 OR x3) AND (!x1 OR !x2) AND (!x1 OR !x3) AND (!x2 OR !x3)" << std::endl;
        
        SAT_Solver solver;
        solver.setNumVars(3);
        solver.addClause({{1, true}, {2, true}, {3, true}});   // x1 OR x2 OR x3
        solver.addClause({{1, false}, {2, false}});             // !x1 OR !x2
        solver.addClause({{1, false}, {3, false}});             // !x1 OR !x3
        solver.addClause({{2, false}, {3, false}});             // !x2 OR !x3
        
        SolverResult result = solver.solve();
        printResult(result, "UNSAT");
    }

    // TEST 6: Incremental SAT (test add_clause during solving)
    // Start with (x1 OR x2), should be SAT
    // Then add (!x1) and (!x2), should become UNSAT
    {
        printTestHeader("Incremental Solving");
        std::cout << "Phase 1: (x1 OR x2)" << std::endl;
        
        SAT_Solver solver;
        solver.setNumVars(2);
        solver.addClause({{1, true}, {2, true}});   // x1 OR x2
        
        SolverResult result1 = solver.solve();
        std::cout << "Phase 1 result: " << (result1 == SolverResult::SATISFIABLE ? "SAT" : "UNSAT") << std::endl;
        
        std::cout << "\nPhase 2: Adding (!x1) and (!x2)" << std::endl;
        solver.reset();  // Reset assignment but keep clauses
        solver.addClause({{1, false}});  // !x1
        solver.addClause({{2, false}});  // !x2
        
        SolverResult result2 = solver.solve();
        printResult(result2, "UNSAT");
    }

    // TEST 7: Larger formula with backtracking
    // (x1 OR x2) AND (x1 OR !x2) AND (!x1 OR x3) AND (!x1 OR !x3)
    {
        printTestHeader("Backtracking Test");
        std::cout << "Formula: (x1 OR x2) AND (x1 OR !x2) AND (!x1 OR x3) AND (!x1 OR !x3)" << std::endl;
        
        SAT_Solver solver;
        solver.setNumVars(3);
        solver.addClause({{1, true}, {2, true}});      // x1 OR x2
        solver.addClause({{1, true}, {2, false}});     // x1 OR !x2
        solver.addClause({{1, false}, {3, true}});     // !x1 OR x3
        solver.addClause({{1, false}, {3, false}});    // !x1 OR !x3
        
        SolverResult result = solver.solve();
        printResult(result, "SAT (x1=T forces the solution)");
        
        if (result == SolverResult::SATISFIABLE) {
            Assignment assignment = solver.getAssignment();
            std::cout << "Assignment: ";
            for (const auto& lit : assignment) {
                std::cout << "x" << lit.var_id << "=" << (lit.is_pos ? "T" : "F") << " ";
            }
            std::cout << std::endl;
        }
    }

    std::cout << "\n" << std::string(60, '=') << std::endl;
    std::cout << "All SAT solver tests completed!" << std::endl;
    std::cout << std::string(60, '=') << std::endl;

    return 0;
}
