#include <iostream>
#include "Theories/TheoryStrings.h"

int main() {
    std::cout << "==================================" << std::endl;
    std::cout << "  String Theory Parser Test      " << std::endl;
    std::cout << "==================================" << std::endl;
    
    TheoryStrings theory;
    
    // Test 1: Simple constant and variable
    std::cout << "\nTest 1: \"abc\"+x=\"de\"+y" << std::endl;
    TheoryAtom atom1 = theory.parseAtom("\"abc\"+x=\"de\"+y", 1);
    
    // Test 2: Variable only on one side
    std::cout << "\nTest 2: x=\"hello\"" << std::endl;
    TheoryAtom atom2 = theory.parseAtom("x=\"hello\"", 2);
    
    // Test 3: Complex concatenation
    std::cout << "\nTest 3: \"a\"+x+\"b\"+y=\"c\"+z" << std::endl;
    TheoryAtom atom3 = theory.parseAtom("\"a\"+x+\"b\"+y=\"c\"+z", 3);
    
    // Test 4: Empty constant
    std::cout << "\nTest 4: \"\"+x=y+\"\"" << std::endl;
    TheoryAtom atom4 = theory.parseAtom("\"\"+x=y+\"\"", 4);
    
    // Test 5: Variables with underscores
    std::cout << "\nTest 5: var_1+var_2=\"test\"" << std::endl;
    TheoryAtom atom5 = theory.parseAtom("var_1+var_2=\"test\"", 5);
    
    // Add some literals and print state
    std::cout << "\n==================================" << std::endl;
    std::cout << "Adding literals and printing state" << std::endl;
    std::cout << "==================================" << std::endl;
    
    theory.addLiteral({1, true});   // "abc"+x="de"+y is asserted
    theory.addLiteral({2, false});  // NOT(x="hello") is asserted
    theory.addLiteral({3, true});   // "a"+x+"b"+y="c"+z is asserted
    
    theory.printState();
    
    // Test getEquations
    std::cout << "\n==================================" << std::endl;
    std::cout << "Testing getEquations()" << std::endl;
    std::cout << "==================================" << std::endl;
    
    auto equations = theory.getEquations();
    std::cout << "Number of active equations: " << equations.size() << std::endl;
    for (const auto& eq : equations) {
        std::cout << "  Equation var" << eq.var_id 
                  << " (negated=" << eq.is_negated << ")" << std::endl;
    }
    
    // Test check() - should return UNKNOWN
    std::cout << "\n==================================" << std::endl;
    std::cout << "Testing check()" << std::endl;
    std::cout << "==================================" << std::endl;
    
    SolverResult result = theory.check();
    std::cout << "Result: " << (result == SolverResult::UNKNOWN ? "UNKNOWN" : 
                                result == SolverResult::SATISFIABLE ? "SAT" : "UNSAT") 
              << std::endl;
    
    // Test reset
    std::cout << "\n==================================" << std::endl;
    std::cout << "Testing reset()" << std::endl;
    std::cout << "==================================" << std::endl;
    
    theory.reset();
    theory.printState();
    
    std::cout << "\n==================================" << std::endl;
    std::cout << "All tests completed!" << std::endl;
    std::cout << "==================================" << std::endl;
    
    return 0;
}
