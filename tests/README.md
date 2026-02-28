# Test Cases for CleanEduSMT

This directory contains test cases for the SMT solver.

## Format

All test files use S-expression notation:
- `(and arg1 arg2)` - logical AND
- `(or arg1 arg2)` - logical OR  
- `(not arg)` - logical NOT (single argument)
- `(= term1 term2)` - equality between terms

## Equality Theory Tests

| File | Expected Result | Description |
|------|----------------|-------------|
| `equality_test1_unsat.txt` | UNSAT | Transitivity violation: x1=x2, x2=x3, ¬(x1=x3) |
| `equality_test2_sat.txt` | SAT | Consistent transitivity: x1=x2, x2=x3, x1=x3 |
| `equality_test3_unsat.txt` | UNSAT | Direct contradiction: x1=x2, ¬(x1=x2) |
| `equality_test4_sat.txt` | SAT | Two disjoint equivalence classes |
| `equality_test5_sat.txt` | SAT | Disjunction with one path satisfiable |
| `equality_test6_unsat.txt` | UNSAT | Disjunction with both paths blocked |
| `equality_test7_unsat_chain.txt` | UNSAT | Long transitivity chain violation |
| `equality_test8_sat_complex.txt` | SAT | Complex nested boolean structure |

## Running Tests

```bash
./smt_solver tests/equality_test1_unsat.txt
# Expected: UNSATISFIABLE

./smt_solver tests/equality_test2_sat.txt
# Expected: SATISFIABLE
```
