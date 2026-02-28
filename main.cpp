#include <iostream>
#include <fstream>
#include <string>
#include "SMT_Solver.h"
#include "Theories/TheoryEquality.h"

int main(int argc, char* argv[]) {
    std::cout << "=== CleanEduSMT Parser Test ===" << std::endl << std::endl;
    
    // Create theory and solver
    TheoryEquality* equality_theory = new TheoryEquality();
    SMT_Solver solver(equality_theory);
    
    // Test 1: Parse from string
    std::cout << "Test 1: Parsing inline formula" << std::endl;
    std::cout << "-------------------------------" << std::endl;
    std::string test1 = "(and (= x1 x2) (and (= x2 x3) (not (= x1 x3))))";
    std::cout << "Input: " << test1 << std::endl << std::endl;
    solver.parseAndPrint(test1);
    
    std::cout << "\n\n";
    
    // Test 2: Parse from file if provided
    if (argc > 1) {
        std::cout << "Test 2: Parsing from file: " << argv[1] << std::endl;
        std::cout << "-------------------------------" << std::endl;
        
        std::ifstream file(argv[1]);
        if (!file.is_open()) {
            std::cerr << "Error: Could not open file " << argv[1] << std::endl;
            delete equality_theory;
            return 1;
        }
        
        std::string content((std::istreambuf_iterator<char>(file)),
                           std::istreambuf_iterator<char>());
        file.close();
        
        std::cout << "File content:" << std::endl;
        std::cout << content << std::endl << std::endl;
        
        // Create fresh solver for this test
        delete equality_theory;
        equality_theory = new TheoryEquality();
        SMT_Solver solver2(equality_theory);
        
        solver2.parseAndPrint(content);
    } else {
        std::cout << "Test 2: Additional tests with different formulas" << std::endl;
        std::cout << "-------------------------------" << std::endl;
        
        // Test OR
        delete equality_theory;
        equality_theory = new TheoryEquality();
        SMT_Solver solver2(equality_theory);
        std::string test2 = "(and (or (= x1 x2) (= x3 x4)) (not (= x1 x2)))";
        std::cout << "Input: " << test2 << std::endl << std::endl;
        solver2.parseAndPrint(test2);
        
        std::cout << "\n\n";
        
        // Test nested
        delete equality_theory;
        equality_theory = new TheoryEquality();
        SMT_Solver solver3(equality_theory);
        std::string test3 = "(and (= x1 x2) (and (= x2 x3) (and (= x3 x4) (not (= x1 x4)))))";
        std::cout << "Input: " << test3 << std::endl << std::endl;
        solver3.parseAndPrint(test3);
    }
    
    std::cout << "\n=== Parsing tests completed ===" << std::endl;
    
    delete equality_theory;
    return 0;
}