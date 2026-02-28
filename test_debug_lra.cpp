#include <iostream>
#include "Theories/LRA_Solver.h"

int main() {
    // x1 >= 5
    // After conversion: -x1 + s = -5
    // With artificial: -x1 + s + a = -5
    // Phase 1: minimize a
    // Pivot x1 in: x1 = 5 + s + a
    // Substitute: -5 - s - a + s + a = -5 ??? 
    
    LRA_Solver solver;
    solver.addConstraint(1, {{1.0, 1}}, 5.0, ">=");
    
    std::vector<std::pair<int, bool>> active = {{1, true}};
    int result = solver.check(active);
    
    std::cout << "\nResult: " << (result == -1 ? "SAT" : "UNSAT") << std::endl;
    
    return 0;
}
