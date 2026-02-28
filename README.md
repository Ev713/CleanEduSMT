# CleanEduSMT

A clean educational SMT (Satisfiability Modulo Theories) solver implementation in C++.

## Overview

This project implements a DPLL(T)-based SMT solver with support for multiple theories:
- **Boolean satisfiability** (SAT) with CDCL (Conflict-Driven Clause Learning)
- **Theory of Equality** with union-find
- **Linear Real Arithmetic** (LRA) with Simplex algorithm
- **String theory** (in progress)

## Architecture

- **SAT Solver**: CDCL with two-watched literals, 1-UIP conflict analysis, and trail-based backtracking
- **Theory Solvers**: Modular theory implementations using lazy SMT approach
- **Theory Integration**: Blocking clauses prevent invalid theory assignments

## Components

### Core Solver
- `SAT_Solver.h/cpp` - CDCL-based SAT solver
- `SMT_Solver.h/cpp` - Main SMT solver orchestrating SAT and theory solvers

### Theories
- `Theories/Theory.h` - Abstract theory interface
- `Theories/TheoryEquality.h/cpp` - Equality theory with union-find
- `Theories/TheoryLinear.h/cpp` - Linear arithmetic parser
- `Theories/LRA_Solver.h/cpp` - Simplex-based LRA decision procedure
- `Theories/TheoryStrings.h/cpp` - String theory (stub)

## Building

```bash
# Build tests
g++ -std=c++17 -o test_lra_decision test_lra_decision.cpp Theories/LRA_Solver.cpp -I.
g++ -std=c++17 -o test_linear_parser test_linear_parser.cpp Theories/TheoryLinear.cpp Theories/LRA_Solver.cpp -I.

# Run tests
./test_lra_decision
./test_linear_parser
```

## Features

### LRA Solver
- Simplex algorithm with Phase 1 feasibility
- Epsilon bounds for strict inequalities
- Support for unrestricted real variables (x = x⁺ - x⁻ decomposition)
- Handles both `<=` and `>=` constraints

### SAT Solver
- Two-watched literal propagation
- 1-UIP conflict analysis
- Trail-based assignment tracking
- Unit clause propagation

### Theory of Equality
- Union-find with path compression
- Efficient transitivity checking
- Conflict explanation generation

## Algorithm Details

**DPLL(T) Framework:**
1. SAT solver finds boolean assignment
2. Theory solvers validate assignment
3. If theory conflict, add blocking clause
4. Repeat until SAT+valid or UNSAT

**LRA Simplex:**
- Converts inequalities to tableau form with slack variables
- Phase 1: Adds artificial variables for infeasible rows
- Pivoting with proper epsilon coefficient scaling
- Lexicographic comparison for strict inequalities

## Testing

Test files demonstrate various capabilities:
- `test_lra_decision.cpp` - LRA feasibility tests
- `test_linear_parser.cpp` - Constraint parsing tests
- Various theory-specific test files in `tests/` directory

## License

Educational project for learning SMT solver internals.
