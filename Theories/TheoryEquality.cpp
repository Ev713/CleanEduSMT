#include "TheoryEquality.h"
#include <iostream>
#include <sstream>

TheoryEquality::TheoryEquality() {}

TheoryEquality::~TheoryEquality() {}

std::string TheoryEquality::find(const std::string& term) {
    // Initialize if not seen before
    if (parent.find(term) == parent.end()) {
        parent[term] = term;
        rank[term] = 0;
    }
    
    // Path compression
    if (parent[term] != term) {
        parent[term] = find(parent[term]);
    }
    
    return parent[term];
}

void TheoryEquality::unionSets(const std::string& term1, const std::string& term2) {
    std::string root1 = find(term1);
    std::string root2 = find(term2);
    
    if (root1 == root2) return;
    
    // Union by rank
    if (rank[root1] < rank[root2]) {
        parent[root1] = root2;
    } else if (rank[root1] > rank[root2]) {
        parent[root2] = root1;
    } else {
        parent[root2] = root1;
        rank[root1]++;
    }
}

bool TheoryEquality::areEqual(const std::string& term1, const std::string& term2) {
    return find(term1) == find(term2);
}

std::pair<std::string, std::string> TheoryEquality::parseEqualityString(const std::string& formula) {
    size_t eq_pos = formula.find('=');
    if (eq_pos == std::string::npos) {
        std::cerr << "Error: No '=' found in equality formula: " << formula << std::endl;
        return {"", ""};
    }
    
    std::string term1 = formula.substr(0, eq_pos);
    std::string term2 = formula.substr(eq_pos + 1);
    
    return {term1, term2};
}

TheoryAtom TheoryEquality::parseAtom(const std::string& atom_str, int var_id) {
    TheoryAtom atom;
    atom.var_id = var_id;
    atom.formula = atom_str;
    
    // Parse and register the equality
    auto [term1, term2] = parseEqualityString(atom_str);
    registerEquality(var_id, term1, term2);
    
    return atom;
}

void TheoryEquality::registerEquality(int var_id, const std::string& term1, const std::string& term2) {
    equality_map[var_id] = {term1, term2};
    
    // Initialize terms in union-find if not present
    find(term1);
    find(term2);
}

void TheoryEquality::addLiteral(Literal lit) {
    current_literals.push_back(lit);
    literal_values[lit.var_id] = lit.is_pos;
}

SolverResult TheoryEquality::check() {
    conflict_core.clear();
    
    std::cout << "[TheoryEquality] Starting check with " << current_literals.size() << " literals" << std::endl;
    
    // First, process all positive equalities (unions)
    std::cout << "[TheoryEquality] Phase 1: Processing positive equalities (unions)" << std::endl;
    for (const auto& lit : current_literals) {
        if (lit.is_pos) {
            auto it = equality_map.find(lit.var_id);
            if (it != equality_map.end()) {
                std::cout << "  Merging: " << it->second.first << " = " << it->second.second << std::endl;
                unionSets(it->second.first, it->second.second);
            }
        }
    }
    
    // Print current equivalence classes
    std::cout << "[TheoryEquality] Current equivalence classes:" << std::endl;
    std::map<std::string, std::vector<std::string>> classes;
    for (const auto& [var_id, terms] : equality_map) {
        std::string root1 = find(terms.first);
        std::string root2 = find(terms.second);
        classes[root1].push_back(terms.first);
        classes[root2].push_back(terms.second);
    }
    for (const auto& [root, members] : classes) {
        std::cout << "  Class [" << root << "]: ";
        std::set<std::string> unique(members.begin(), members.end());
        for (const auto& m : unique) {
            std::cout << m << " ";
        }
        std::cout << std::endl;
    }
    
    // Then check all negative equalities (disequalities)
    std::cout << "[TheoryEquality] Phase 2: Checking disequalities" << std::endl;
    for (const auto& lit : current_literals) {
        if (!lit.is_pos) {
            auto it = equality_map.find(lit.var_id);
            if (it != equality_map.end()) {
                std::cout << "  Checking: " << it->second.first << " != " << it->second.second;
                if (areEqual(it->second.first, it->second.second)) {
                    std::cout << " ... CONFLICT! They are in the same equivalence class!" << std::endl;
                    
                    // Conflict: terms are equal but we require them to be different
                    conflict_core.push_back(lit);
                    
                    // Find the equalities that caused this connection
                    for (const auto& pos_lit : current_literals) {
                        if (pos_lit.is_pos) {
                            conflict_core.push_back(pos_lit);
                        }
                    }
                    
                    std::cout << "[TheoryEquality] UNSATISFIABLE - conflict found!" << std::endl;
                    return SolverResult::UNSATISFIABLE;
                } else {
                    std::cout << " ... OK (different classes)" << std::endl;
                }
            }
        }
    }
    
    std::cout << "[TheoryEquality] SATISFIABLE - no conflicts found!" << std::endl;
    return SolverResult::SATISFIABLE;
}

std::vector<Literal> TheoryEquality::explain() {
    return conflict_core;
}

void TheoryEquality::reset() {
    current_literals.clear();
    literal_values.clear();
    parent.clear();
    rank.clear();
    conflict_core.clear();
}

std::string TheoryEquality::generateRandomFormula(const std::vector<std::string>& var_names, int num_equations, unsigned int seed) {
    if (var_names.empty() || num_equations <= 0) {
        return "";
    }
    
    std::mt19937 rng(seed == 0 ? std::time(nullptr) : seed);
    std::uniform_int_distribution<int> var_dist(0, var_names.size() - 1);
    std::uniform_int_distribution<int> op_dist(0, 1);  // 0 = equality, 1 = disequality
    
    std::string result = "(and";
    for (int i = 0; i < num_equations; ++i) {
        std::string var1 = var_names[var_dist(rng)];
        std::string var2 = var_names[var_dist(rng)];
        
        // Avoid trivial self-equality
        if (var1 == var2 && var_names.size() > 1) {
            var2 = var_names[(var_dist(rng) + 1) % var_names.size()];
        }
        
        if (op_dist(rng) == 0) {
            // Equality
            result += " (= " + var1 + " " + var2 + ")";
        } else {
            // Disequality
            result += " (not (= " + var1 + " " + var2 + "))";
        }
    }
    result += ")";
    return result;
}
