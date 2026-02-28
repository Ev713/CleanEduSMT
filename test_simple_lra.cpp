#include <iostream>
#include "Theories/LRA_Solver.h"

int main() {
    // Simplest possible test: x1 >= 0
    LRA_Solver solver;
    solver.addConstraint(1, {{1.0, 1}}, 0.0, ">=");
    
    std::vector<std::pair<int, bool>> active = {{1, true}};
    int result = solver.check(active);
    
    std::cout << "\nFinal result: " << (result == -1 ? "SAT" : "UNSAT") << std::endl;
    std::cout << "Expected: SAT" << std::endl;
    
    return 0;
}
