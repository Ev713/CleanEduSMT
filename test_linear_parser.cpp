#include <iostream>
#include <fstream>
#include <string>
#include "Theories/TheoryLinear.h"

std::string readFile(const std::string& filename) {
    std::ifstream file(filename);
    if (!file.is_open()) {
        std::cerr << "Error: Could not open file " << filename << std::endl;
        return "";
    }
    
    std::string content;
    std::string line;
    while (std::getline(file, line)) {
        // Skip comments and empty lines
        if (line.empty() || line[0] == ';') continue;
        content += line + " ";
    }
    return content;
}

void testLinearParser(const std::string& filename) {
    std::cout << "\n======================================" << std::endl;
    std::cout << "Testing: " << filename << std::endl;
    std::cout << "======================================" << std::endl;
    
    std::string formula = readFile(filename);
    if (formula.empty()) {
        std::cout << "ERROR: Empty or missing file" << std::endl;
        return;
    }
    
    std::cout << "Formula: " << formula << std::endl;
    
    TheoryLinear theory;
    TheoryAtom atom = theory.parseAtom(formula, 1);
    
    if (atom.var_id > 0) {
        std::cout << "✓ Parser succeeded" << std::endl;
    } else {
        std::cout << "✗ Parser failed" << std::endl;
    }
}

int main() {
    std::cout << "======================================" << std::endl;
    std::cout << "  Linear Theory Parser Tests         " << std::endl;
    std::cout << "======================================" << std::endl;
    
    testLinearParser("tests/linear_test1_sat_simple.txt");
    testLinearParser("tests/linear_test2_sat_two_vars.txt");
    testLinearParser("tests/linear_test3_sat_complex.txt");
    testLinearParser("tests/linear_test4_negative.txt");
    testLinearParser("tests/linear_test5_const_right.txt");
    
    std::cout << "\n======================================" << std::endl;
    std::cout << "All parser tests completed!" << std::endl;
    std::cout << "======================================" << std::endl;
    
    return 0;
}
