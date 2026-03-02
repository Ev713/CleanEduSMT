#include <iostream>
#include "../SMT_Solver.h"
#include "../Theories/TheoryStrings.h"

int main() {
    TheoryStrings string_theory;
    
    std::string test1 = "(= x1 x2)";
    std::cout << "Testing: " << test1 << std::endl;
    
    SMT_Solver solver(&string_theory);
    solver.initialize(test1);
    
    std::cout << "Calling solve()..." << std::endl;
    auto result = solver.solve();
    
    std::cout << "Result: ";
    if (result == SolverResult::SATISFIABLE) {
        std::cout << "SAT" << std::endl;
    } else if (result == SolverResult::UNSATISFIABLE) {
        std::cout << "UNSAT" << std::endl;
    } else {
        std::cout << "UNKNOWN" << std::endl;
    }
    
    return 0;
}
