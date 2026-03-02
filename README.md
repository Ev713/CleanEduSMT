# CleanEduSMT

A clean educational SMT (Satisfiability Modulo Theories) solver implementation in C++.

## Overview

This project implements a DPLL(T)-based SMT solver with support for multiple theories:
- **Boolean satisfiability** (SAT) with CDCL (Conflict-Driven Clause Learning)
- **Theory of Equality** with union-find
- **Linear Real Arithmetic** (LRA) with Simplex algorithm
- **String theory** with Z3-str word equation solving

## Architecture

- **SAT Solver**: CDCL with two-watched literals, 1-UIP conflict analysis, and trail-based backtracking
- **SMT Solver**: **Tseitin encoding** converts arbitrary boolean formulas to CNF for CDCL
- **Theory Solvers**: Modular theory implementations using lazy SMT approach
- **Theory Integration**: Blocking clauses prevent invalid theory assignments

## Components

### Core Solver
- `SAT_Solver.h/cpp` - CDCL-based SAT solver
- `SMT_Solver.h/cpp` - Main SMT solver with Tseitin encoding for CNF conversion

### Theories
- `Theories/Theory.h` - Abstract theory interface
- `Theories/TheoryEquality.h/cpp` - Equality theory with union-find
- `Theories/TheoryLinear.h/cpp` - Linear arithmetic parser
- `Theories/LRA_Solver.h/cpp` - Simplex-based LRA decision procedure
- `Theories/TheoryStrings.h/cpp` - String theory with Z3-str algorithm

## Key Features

### Tseitin Encoding (NEW!)
The SMT solver now implements **Tseitin encoding** to convert arbitrary boolean formulas to CNF:
- Handles `(and ...)`, `(or ...)`, `(not ...)` operators
- Atom caching ensures duplicate theory atoms use the same variable
- Generates equisatisfiable CNF with linear size growth O(n)
- See [TSEITIN_ENCODING.md](TSEITIN_ENCODING.md) for detailed explanation

**Why it matters**: CDCL is fundamentally a CNF algorithm. Without CNF conversion, the SAT solver would have zero clauses and return trivially satisfiable results. Tseitin encoding enables proper boolean structure checking.

### LRA Solver
- Simplex algorithm with Phase 1 feasibility
- Epsilon bounds for strict inequalities (q + k·ε representation)
- Support for unrestricted real variables (x = x⁺ - x⁻ decomposition)
- Handles `<`, `<=`, `>`, `>=`, `=`, `!=` operators

### String Theory
- Z3-str algorithm for word equation solving
- Reduction rules: HEAD-CONST-RMV, TAIL-CONST-RMV, CONCRETIZE, SPLIT
- Admissibility guards prevent infinite splitting
- VarMeta tracking for termination
- Handles concatenation, variables, and string constants

### SAT Solver
- Two-watched literal propagation
- 1-UIP conflict analysis  
- Trail-based assignment tracking
- Unit clause propagation

### Theory of Equality
- Union-find with path compression
- Efficient transitivity checking
- Conflict explanation generation

### Random Formula Generation
All solvers support reproducible random formula generation with configurable parameters:
- `SAT_Solver::generateRandomFormula()` - Random CNF formulas
- `TheoryEquality::generateRandomFormula()` - Equality/disequality constraints
- `TheoryLinear::generateRandomFormula()` - Linear arithmetic constraints
- `TheoryStrings::generateRandomFormula()` - Word equations
- `SMT_Solver::generateRandomFormula()` - Combined boolean + theory formulas

## Building

```bash
# Build Tseitin encoding test
g++ -std=c++17 -o test_tseitin test_tseitin.cpp SMT_Solver.cpp SAT_Solver.cpp \
    Theories/TheoryEquality.cpp -I.

# Build LRA tests
g++ -std=c++17 -o test_lra_decision test_lra_decision.cpp Theories/LRA_Solver.cpp -I.
g++ -std=c++17 -o test_linear_parser test_linear_parser.cpp \
    Theories/TheoryLinear.cpp Theories/LRA_Solver.cpp -I.

# Build string theory test
g++ -std=c++17 -o test_strings test_strings.cpp Theories/TheoryStrings.cpp -I.

# Build random generation test
g++ -std=c++17 -o test_random test_random_generators.cpp SAT_Solver.cpp \
    Theories/TheoryEquality.cpp Theories/TheoryLinear.cpp \
    Theories/LRA_Solver.cpp Theories/TheoryStrings.cpp SMT_Solver.cpp -I.

# Run tests
./test_tseitin      # Tseitin encoding + SMT integration
./test_lra_decision # LRA Simplex algorithm
./test_strings      # String theory Z3-str algorithm
./test_random       # Random formula generation
```

## Algorithm Details

**DPLL(T) Framework:**
1. SAT solver finds boolean assignment
2. Theory solvers validate assignment
3. If theory conflict, add blocking clause
4. Repeat until SAT+valid or UNSAT

**Tseitin Encoding:**
- Converts arbitrary boolean formulas to CNF
- Allocates fresh variables for subformulas
- Adds biconditional clauses for equivalence
- Atom caching ensures consistency
- Linear size growth O(n) for n operators

**LRA Simplex:**
- Converts inequalities to tableau form with slack variables
- Phase 1: Adds artificial variables for infeasible rows
- Pivoting with proper epsilon coefficient scaling
- Lexicographic comparison for strict inequalities
- Unrestricted variables via x = x⁺ - x⁻ decomposition

**String Theory Z3-str:**
- Worklist-driven reduction algorithm
- Flattens word equations into canonical form
- Applies reduction rules until fixpoint
- Generates split options for variables
- Admissibility checks prevent cyclic splitting

## Testing

Test files demonstrate various capabilities:
- `test_tseitin.cpp` - Tseitin encoding and SMT integration (6 tests)
- `test_lra_decision.cpp` - LRA feasibility tests
- `test_linear_parser.cpp` - Constraint parsing tests
- `test_strings.cpp` - String theory word equations (12 tests)
- `test_random_generators.cpp` - Random formula generation for all solvers

## Documentation

- [TSEITIN_ENCODING.md](TSEITIN_ENCODING.md) - Detailed Tseitin encoding explanation
- [TSEITIN_IMPLEMENTATION_SUMMARY.md](TSEITIN_IMPLEMENTATION_SUMMARY.md) - Implementation summary

## License

Educational project for learning SMT solver internals.
