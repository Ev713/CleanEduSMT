#include <iostream>
#include <fstream>
#include <string>
#include "SMT_Solver.h"
#include "Theories/TheoryEquality.h"
#include "Theories/TheoryLinear.h"
#include "Theories/TheoryStrings.h"

int main(int argc, char* argv[]) {
    std::cout << "=== CleanEduSMT Parser Test ===" << std::endl << std::endl;
    
    // Default test
    std::string test1 = "(and (= x1 x2) (and (= x2 x3) (not (= x1 x3))))";
    
    // Test 1: Parse from file if provided
    if (argc > 1) {
        std::cout << "Test 1: Parsing inline formula" << std::endl;
        std::cout << "-------------------------------" << std::endl;
        std::cout << "Input: " << test1 << std::endl << std::endl;
        
        std::ifstream file(argv[1]);
        if (!file.is_open()) {
            std::cerr << "Error: Could not open file " << argv[1] << std::endl;
            return 1;
        }
        
        std::string content((std::istreambuf_iterator<char>(file)),
                           std::istreambuf_iterator<char>());
        file.close();
        
        // Determine theory from filename
        Theory* theory = nullptr;
        std::string filename = argv[1];
        if (filename.find("equality") != std::string::npos) {
            theory = new TheoryEquality();
        } else if (filename.find("linear") != std::string::npos) {
            theory = new TheoryLinear();
        } else if (filename.find("string") != std::string::npos) {
            theory = new TheoryStrings();
        } else {
            std::cerr << "Error: Could not determine theory from filename" << std::endl;
            return 1;
        }
        
        SMT_Solver solver(theory);
        solver.initialize(content);
        SolverResult result = solver.solve();
        
        std::cout << "Result: ";
        switch (result) {
            case SolverResult::SATISFIABLE:
                std::cout << "SAT" << std::endl;
                break;
            case SolverResult::UNSATISFIABLE:
                std::cout << "UNSAT" << std::endl;
                break;
            case SolverResult::UNKNOWN:
                std::cout << "UNKNOWN" << std::endl;
                break;
        }
        
        delete theory;
    } else {
        std::cout << "Usage: " << argv[0] << " <formula_file>" << std::endl;
    }
    
    std::cout << "\n=== Parsing tests completed ===" << std::endl;
    

    return 0;
}