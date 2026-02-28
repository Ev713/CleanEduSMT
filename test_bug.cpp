#include <iostream>
#include "Theories/LRA_Solver.h"

int main() {
    LRA_Solver solver;
    solver.addConstraint(1, {{1.0, 1}, {1.0, 2}}, 5.0, "<=");  // x1 + x2 <= 5
    solver.addConstraint(2, {{1.0, 1}}, 10.0, ">=");            // x1 >= 10
    
    std::vector<std::pair<int, bool>> active = {{1, true}, {2, true}};
    int result = solver.check(active);
    
    std::cout << "Result: " << (result == -1 ? "SAT" : "UNSAT (conflict: " + std::to_string(result) + ")") << std::endl;
    std::cout << "Expected: SAT (e.g., x1=10, x2=-5 gives 10+(-5)=5<=5 and 10>=10)" << std::endl;
    
    return 0;
}
