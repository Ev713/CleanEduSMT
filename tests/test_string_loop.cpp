#include <iostream>
#include "../SMT_Solver.h"
#include "../Theories/TheoryStrings.h"

int main() {
    TheoryStrings string_theory;
    
    std::string test = "(and (= x1 x2) (or (= x1 + \"q\" + x2 x2 + x2) (= x2 + x2 x2 + x1 + x1)))";
    std::cout << "Testing: " << test << std::endl;
    
    SMT_Solver solver(&string_theory);
    std::cout << "Initializing..." << std::endl;
    solver.initialize(test);
    
    std::cout << "Solving..." << std::endl;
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
