#include <iostream>
#include "../SMT_Solver.h"
#include "../Theories/TheoryStrings.h"

int main() {
    TheoryStrings string_theory;
    
    std::string test = "(= x1 x2)";
    std::cout << "Testing simple: " << test << std::endl;
    
    SMT_Solver solver(&string_theory);
    solver.initialize(test);
    
    // Manually check what the theory does
    Literal lit{1, true};  // var1 = true
    string_theory.reset();
    string_theory.addLiteral(lit);
    
    std::cout << "Checking theory..." << std::endl;
    auto result = string_theory.check();
    
    if (result == SolverResult::SATISFIABLE) {
        std::cout << "Theory says: SAT" << std::endl;
    } else if (result == SolverResult::UNSATISFIABLE) {
        std::cout << "Theory says: UNSAT" << std::endl;
        auto conflict = string_theory.explain();
        std::cout << "Conflict size: " << conflict.size() << std::endl;
        for (const auto& c : conflict) {
            std::cout << "  var" << c.var_id << (c.is_pos ? "=T" : "=F") << std::endl;
        }
    } else {
        std::cout << "Theory says: UNKNOWN" << std::endl;
    }
    
    return 0;
}
