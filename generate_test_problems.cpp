#include <fstream>
#include <iostream>
#include <vector>
#include <string>
#include <random>
#include <sstream>
#include <map>
#include <set>
#include <algorithm>
#include <filesystem>

// Helper function to generate a random boolean formula structure
std::string generateBooleanStructure(int num_atoms, int num_clauses, int max_clause_size, unsigned int seed) {
    std::mt19937 rng(seed);
    std::uniform_int_distribution<int> atom_dist(1, num_atoms);
    std::uniform_int_distribution<int> size_dist(1, std::min(max_clause_size, num_atoms));
    std::uniform_int_distribution<int> neg_dist(0, 1);
    
    std::ostringstream oss;
    oss << "(and";
    
    for (int i = 0; i < num_clauses; i++) {
        int clause_size = size_dist(rng);
        
        if (clause_size == 1) {
            // Single literal (not a clause, just an atom or its negation)
            int atom_id = atom_dist(rng);
            if (neg_dist(rng) == 1) {
                oss << " (not ATOM" << atom_id << ")";
            } else {
                oss << " ATOM" << atom_id;
            }
        } else {
            // OR clause with multiple literals
            oss << " (or";
            for (int j = 0; j < clause_size; j++) {
                int atom_id = atom_dist(rng);
                if (neg_dist(rng) == 1) {
                    oss << " (not ATOM" << atom_id << ")";
                } else {
                    oss << " ATOM" << atom_id;
                }
            }
            oss << ")";
        }
    }
    
    oss << ")";
    return oss.str();
}

// Helper function to substitute atoms in formula
std::string substituteAtoms(const std::string& formula, const std::map<int, std::string>& atom_map) {
    std::string result = formula;
    
    // Replace ATOM1, ATOM2, ... with actual theory atoms
    // IMPORTANT: Replace in descending order to avoid issues with ATOM10 vs ATOM1
    std::vector<int> ids;
    for (const auto& [id, atom] : atom_map) {
        ids.push_back(id);
    }
    std::sort(ids.rbegin(), ids.rend()); // descending order
    
    for (int id : ids) {
        std::string placeholder = "ATOM" + std::to_string(id);
        std::string atom = atom_map.at(id);
        size_t pos = 0;
        while ((pos = result.find(placeholder, pos)) != std::string::npos) {
            result.replace(pos, placeholder.length(), atom);
            pos += atom.length();
        }
    }
    
    return result;
}

// Generate atoms for equality theory
std::map<int, std::string> generateEqualityAtoms(int num_atoms, const std::vector<std::string>& var_names, unsigned int seed) {
    std::mt19937 rng(seed);
    std::uniform_int_distribution<int> var_dist(0, var_names.size() - 1);
    
    std::map<int, std::string> atoms;
    for (int i = 1; i <= num_atoms; i++) {
        std::string var1 = var_names[var_dist(rng)];
        std::string var2 = var_names[var_dist(rng)];
        if (var1 == var2 && var_names.size() > 1) {
            var2 = var_names[(var_dist(rng) + 1) % var_names.size()];
        }
        atoms[i] = "(= " + var1 + " " + var2 + ")";
    }
    return atoms;
}

// Generate atoms for linear theory
std::map<int, std::string> generateLinearAtoms(int num_atoms, const std::vector<std::string>& var_names, unsigned int seed) {
    std::mt19937 rng(seed);
    std::uniform_int_distribution<int> var_dist(0, var_names.size() - 1);
    std::uniform_int_distribution<int> terms_dist(1, std::min(3, (int)var_names.size()));
    std::uniform_int_distribution<int> coeff_dist(1, 10);
    std::uniform_int_distribution<int> const_dist(-10, 10);
    std::uniform_int_distribution<int> op_dist(0, 5); // <, <=, >, >=, =, !=
    
    std::vector<std::string> ops = {"<", "<=", ">", ">=", "=", "!="};
    
    std::map<int, std::string> atoms;
    for (int i = 1; i <= num_atoms; i++) {
        std::ostringstream oss;
        oss << "(";
        
        // Left side
        int num_terms = terms_dist(rng);
        std::set<int> used_vars;
        for (int j = 0; j < num_terms; j++) {
            int var_idx;
            do {
                var_idx = var_dist(rng);
            } while (used_vars.count(var_idx) && used_vars.size() < var_names.size());
            used_vars.insert(var_idx);
            
            int coeff = coeff_dist(rng);
            if (j > 0) oss << " + ";
            oss << coeff << " * " << var_names[var_idx];
        }
        
        // Operator
        oss << " " << ops[op_dist(rng)] << " ";
        
        // Right side (constant for simplicity)
        oss << const_dist(rng);
        oss << ")";
        
        atoms[i] = oss.str();
    }
    return atoms;
}

// Generate atoms for string theory
std::map<int, std::string> generateStringAtoms(int num_atoms, const std::vector<std::string>& var_names, unsigned int seed) {
    std::mt19937 rng(seed);
    std::uniform_int_distribution<int> var_dist(0, var_names.size() - 1);
    std::uniform_int_distribution<int> terms_dist(1, 3);
    std::uniform_int_distribution<int> len_dist(0, 5);
    std::uniform_int_distribution<int> char_dist('a', 'z');
    std::uniform_int_distribution<int> term_type(0, 1);
    
    std::map<int, std::string> atoms;
    for (int i = 1; i <= num_atoms; i++) {
        std::ostringstream oss;
        oss << "(= ";
        
        // Left side
        int lhs_terms = terms_dist(rng);
        for (int j = 0; j < lhs_terms; j++) {
            if (j > 0) oss << " + ";
            
            if (term_type(rng) == 0 || j == 0) {
                oss << var_names[var_dist(rng)];
            } else {
                int len = len_dist(rng);
                oss << "\"";
                for (int k = 0; k < len; k++) {
                    oss << static_cast<char>(char_dist(rng));
                }
                oss << "\"";
            }
        }
        
        oss << " ";
        
        // Right side
        int rhs_terms = terms_dist(rng);
        for (int j = 0; j < rhs_terms; j++) {
            if (j > 0) oss << " + ";
            
            if (term_type(rng) == 0 || j == 0) {
                oss << var_names[var_dist(rng)];
            } else {
                int len = len_dist(rng);
                oss << "\"";
                for (int k = 0; k < len; k++) {
                    oss << static_cast<char>(char_dist(rng));
                }
                oss << "\"";
            }
        }
        
        oss << ")";
        atoms[i] = oss.str();
    }
    return atoms;
}

int main() {
    // Create output directory
    std::filesystem::create_directory("test_problems");
    
    // Theory configurations: {num_vars, num_atoms, num_clauses, max_clause_size, num_instances}
    std::vector<std::tuple<int, int, int, int, int>> configs = {
        {2, 3, 3, 2, 22},          // Small
        {5, 6, 8, 3, 22},
        {10, 12, 15, 3, 19},
        {20, 25, 30, 4, 19},
        {30, 40, 50, 4, 17},
        {50, 60, 80, 4, 16},
        {75, 90, 120, 5, 14},
        {100, 120, 150, 5, 14},
        {150, 180, 220, 5, 12},
        {200, 250, 300, 5, 12},
        {250, 300, 400, 5, 10},
        {300, 350, 500, 6, 10},
        {400, 450, 600, 6, 7},
        {500, 600, 800, 6, 7}       // Large (500 vars, 600 atoms, 800 clauses)
    };
    
    int file_counter = 1;
    
    for (const auto& [num_vars, num_atoms, num_clauses, max_clause_size, num_instances] : configs) {
        // Generate variable names
        std::vector<std::string> var_names;
        for (int i = 0; i < num_vars; i++) {
            var_names.push_back("x" + std::to_string(i + 1));
        }
        
        // Generate instances for each theory
        for (int instance = 0; instance < num_instances; instance++) {
            unsigned int seed = file_counter * 1000 + instance;
            
            // Generate boolean structure (same for all theories)
            std::string boolean_structure = generateBooleanStructure(num_atoms, num_clauses, max_clause_size, seed);
            
            // Equality Theory
            {
                auto atoms = generateEqualityAtoms(num_atoms, var_names, seed);
                std::string formula = substituteAtoms(boolean_structure, atoms);
                
                std::string filename = "test_problems/equality_v" + std::to_string(num_vars) + 
                                      "_a" + std::to_string(num_atoms) +
                                      "_c" + std::to_string(num_clauses) + 
                                      "_" + std::to_string(instance + 1) + ".txt";
                std::ofstream file(filename);
                file << "// Equality Theory Test Problem\n";
                file << "// Variables: " << num_vars << "\n";
                file << "// Atoms: " << num_atoms << "\n";
                file << "// Clauses: " << num_clauses << "\n";
                file << "// Instance: " << (instance + 1) << "\n\n";
                file << formula << "\n";
                file.close();
                std::cout << "Created: " << filename << std::endl;
            }
            
            // Linear Theory
            {
                auto atoms = generateLinearAtoms(num_atoms, var_names, seed + 100);
                std::string formula = substituteAtoms(boolean_structure, atoms);
                
                std::string filename = "test_problems/linear_v" + std::to_string(num_vars) + 
                                      "_a" + std::to_string(num_atoms) +
                                      "_c" + std::to_string(num_clauses) + 
                                      "_" + std::to_string(instance + 1) + ".txt";
                std::ofstream file(filename);
                file << "// Linear Arithmetic Theory Test Problem\n";
                file << "// Variables: " << num_vars << "\n";
                file << "// Atoms: " << num_atoms << "\n";
                file << "// Clauses: " << num_clauses << "\n";
                file << "// Instance: " << (instance + 1) << "\n\n";
                file << formula << "\n";
                file.close();
                std::cout << "Created: " << filename << std::endl;
            }
            
            // String Theory
            {
                auto atoms = generateStringAtoms(num_atoms, var_names, seed + 200);
                std::string formula = substituteAtoms(boolean_structure, atoms);
                
                std::string filename = "test_problems/strings_v" + std::to_string(num_vars) + 
                                      "_a" + std::to_string(num_atoms) +
                                      "_c" + std::to_string(num_clauses) + 
                                      "_" + std::to_string(instance + 1) + ".txt";
                std::ofstream file(filename);
                file << "// String Theory Test Problem\n";
                file << "// Variables: " << num_vars << "\n";
                file << "// Atoms: " << num_atoms << "\n";
                file << "// Clauses: " << num_clauses << "\n";
                file << "// Instance: " << (instance + 1) << "\n\n";
                file << formula << "\n";
                file.close();
                std::cout << "Created: " << filename << std::endl;
            }
        }
        
        file_counter++;
    }
    
    std::cout << "\nTest problem generation complete!" << std::endl;
    int total = 0;
    for (const auto& [_, __, ___, ____, num_instances] : configs) {
        total += num_instances * 3;
    }
    std::cout << "Total files created: " << total << std::endl;
    
    return 0;
}
