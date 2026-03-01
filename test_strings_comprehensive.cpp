#include "Theories/TheoryStrings.h"
#include <iostream>
#include <cassert>

void test_simple_sat() {
    std::cout << "=== Test 1: Simple SAT (x = \"hello\") ===" << std::endl;
    TheoryStrings theory;
    theory.parseAtom("x=\"hello\"", 1);
    theory.addLiteral(Literal{1, true});
    SolverResult result = theory.check();
    assert(result == SolverResult::SATISFIABLE);
    std::cout << "✓ Passed\n" << std::endl;
}

void test_simple_unsat() {
    std::cout << "=== Test 2: Simple UNSAT (\"a\" = \"b\") ===" << std::endl;
    TheoryStrings theory;
    theory.parseAtom("\"a\"=\"b\"", 1);
    theory.addLiteral(Literal{1, true});
    SolverResult result = theory.check();
    assert(result == SolverResult::UNSATISFIABLE);
    std::cout << "✓ Passed\n" << std::endl;
}

void test_concatenation() {
    std::cout << "=== Test 3: Concatenation (x+y = \"hello\") ===" << std::endl;
    TheoryStrings theory;
    theory.parseAtom("x+y=\"hello\"", 1);
    theory.addLiteral(Literal{1, true});
    SolverResult result = theory.check();
    assert(result == SolverResult::SATISFIABLE);
    std::cout << "✓ Passed (x=\"\", y=\"hello\")\n" << std::endl;
}

void test_prefix_removal() {
    std::cout << "=== Test 4: Prefix removal (\"ab\"+x = \"abc\") ===" << std::endl;
    TheoryStrings theory;
    theory.parseAtom("\"ab\"+x=\"abc\"", 1);
    theory.addLiteral(Literal{1, true});
    SolverResult result = theory.check();
    assert(result == SolverResult::SATISFIABLE);
    std::cout << "✓ Passed (x=\"c\")\n" << std::endl;
}

void test_suffix_removal() {
    std::cout << "=== Test 5: Suffix removal (x+\"cd\" = \"abcd\") ===" << std::endl;
    TheoryStrings theory;
    theory.parseAtom("x+\"cd\"=\"abcd\"", 1);
    theory.addLiteral(Literal{1, true});
    SolverResult result = theory.check();
    assert(result == SolverResult::SATISFIABLE);
    std::cout << "✓ Passed (x=\"ab\")\n" << std::endl;
}

void test_disequality_sat() {
    std::cout << "=== Test 6: Disequality SAT (x != \"hello\") ===" << std::endl;
    TheoryStrings theory;
    theory.parseAtom("x=\"hello\"", 1);
    theory.addLiteral(Literal{1, false});  // Negated
    SolverResult result = theory.check();
    assert(result == SolverResult::SATISFIABLE);
    std::cout << "✓ Passed (x=\"\" works)\n" << std::endl;
}

void test_conflicting_assignments() {
    std::cout << "=== Test 7: Conflicting assignments (x=\"a\", x=\"b\") ===" << std::endl;
    TheoryStrings theory;
    theory.parseAtom("x=\"a\"", 1);
    theory.parseAtom("x=\"b\"", 2);
    theory.addLiteral(Literal{1, true});
    theory.addLiteral(Literal{2, true});
    SolverResult result = theory.check();
    assert(result == SolverResult::UNSATISFIABLE);
    std::cout << "✓ Passed\n" << std::endl;
}

void test_variable_substitution() {
    std::cout << "=== Test 8: Variable substitution (x=\"a\", x+y=\"ab\") ===" << std::endl;
    TheoryStrings theory;
    theory.parseAtom("x=\"a\"", 1);
    theory.parseAtom("x+y=\"ab\"", 2);
    theory.addLiteral(Literal{1, true});
    theory.addLiteral(Literal{2, true});
    SolverResult result = theory.check();
    assert(result == SolverResult::SATISFIABLE);
    std::cout << "✓ Passed (x=\"a\", y=\"b\")\n" << std::endl;
}

void test_complex_equation() {
    std::cout << "=== Test 9: Complex (\"a\"+x+\"b\" = \"aXb\") ===" << std::endl;
    TheoryStrings theory;
    theory.parseAtom("\"a\"+x+\"b\"=\"aXb\"", 1);
    theory.addLiteral(Literal{1, true});
    SolverResult result = theory.check();
    assert(result == SolverResult::SATISFIABLE);
    std::cout << "✓ Passed (x=\"X\")\n" << std::endl;
}

void test_empty_string() {
    std::cout << "=== Test 10: Empty string (x+x=\"\") ===" << std::endl;
    TheoryStrings theory;
    theory.parseAtom("x+x=\"\"", 1);
    theory.addLiteral(Literal{1, true});
    SolverResult result = theory.check();
    assert(result == SolverResult::SATISFIABLE);
    std::cout << "✓ Passed (x=\"\")\n" << std::endl;
}

void test_prefix_mismatch() {
    std::cout << "=== Test 11: Prefix mismatch (\"abc\" = \"def\") ===" << std::endl;
    TheoryStrings theory;
    theory.parseAtom("\"abc\"=\"def\"", 1);
    theory.addLiteral(Literal{1, true});
    SolverResult result = theory.check();
    assert(result == SolverResult::UNSATISFIABLE);
    std::cout << "✓ Passed\n" << std::endl;
}

void test_suffix_mismatch() {
    std::cout << "=== Test 12: Suffix mismatch (x+\"a\" = \"b\") ===" << std::endl;
    TheoryStrings theory;
    theory.parseAtom("x+\"a\"=\"b\"", 1);
    theory.addLiteral(Literal{1, true});
    SolverResult result = theory.check();
    assert(result == SolverResult::UNSATISFIABLE);
    std::cout << "✓ Passed\n" << std::endl;
}

int main() {
    std::cout << "========================================" << std::endl;
    std::cout << "  TheoryStrings Z3-str Algorithm Tests" << std::endl;
    std::cout << "========================================\n" << std::endl;
    
    try {
        test_simple_sat();
        test_simple_unsat();
        test_concatenation();
        test_prefix_removal();
        test_suffix_removal();
        test_disequality_sat();
        test_conflicting_assignments();
        test_variable_substitution();
        test_complex_equation();
        test_empty_string();
        test_prefix_mismatch();
        test_suffix_mismatch();
        
        std::cout << "========================================" << std::endl;
        std::cout << "  ✅ All 12 tests passed!" << std::endl;
        std::cout << "========================================" << std::endl;
    } catch (const std::exception& e) {
        std::cerr << "\n❌ Test failed with exception: " << e.what() << std::endl;
        return 1;
    }
    
    return 0;
}
