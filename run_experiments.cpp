#include "SMT_Solver.h"
#include "Theories/TheoryEquality.h"
#include "Theories/TheoryLinear.h"
#include "Theories/TheoryStrings.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <chrono>
#include <vector>
#include <string>
#include <filesystem>

namespace fs = std::filesystem;

struct TestResult {
    std::string filename;
    std::string theory;
    int num_vars;
    int num_atoms;
    int num_clauses;
    int instance;
    SolverResult result;
    double time_ms;
    bool error;
    std::string error_msg;
};

std::string resultToString(SolverResult res) {
    switch (res) {
        case SolverResult::SATISFIABLE: return "SAT";
        case SolverResult::UNSATISFIABLE: return "UNSAT";
        case SolverResult::UNKNOWN: return "UNKNOWN";
        default: return "ERROR";
    }
}

void parseFilename(const std::string& filename, std::string& theory, int& vars, int& atoms, int& clauses, int& instance) {
    // Format: theory_v{vars}_a{atoms}_c{clauses}_{instance}.txt
    size_t pos = 0;
    
    // Extract theory name
    size_t underscore = filename.find('_');
    theory = filename.substr(0, underscore);
    pos = underscore + 1;
    
    // Extract vars (skip 'v')
    pos++; // skip 'v'
    size_t next = filename.find('_', pos);
    vars = std::stoi(filename.substr(pos, next - pos));
    pos = next + 1;
    
    // Extract atoms (skip 'a')
    pos++; // skip 'a'
    next = filename.find('_', pos);
    atoms = std::stoi(filename.substr(pos, next - pos));
    pos = next + 1;
    
    // Extract clauses (skip 'c')
    pos++; // skip 'c'
    next = filename.find('_', pos);
    clauses = std::stoi(filename.substr(pos, next - pos));
    pos = next + 1;
    
    // Extract instance (before .txt)
    next = filename.find('.', pos);
    instance = std::stoi(filename.substr(pos, next - pos));
}

TestResult runTest(const std::string& filepath) {
    TestResult result;
    result.error = false;
    
    // Parse filename
    std::string filename = fs::path(filepath).filename().string();
    parseFilename(filename, result.theory, result.num_vars, result.num_atoms, result.num_clauses, result.instance);
    result.filename = filename;
    
    try {
        // Create appropriate theory solver
        Theory* theory = nullptr;
        if (result.theory == "equality") {
            theory = new TheoryEquality();
        } else if (result.theory == "linear") {
            theory = new TheoryLinear();
        } else if (result.theory == "strings") {
            theory = new TheoryStrings();
        } else {
            result.error = true;
            result.error_msg = "Unknown theory: " + result.theory;
            return result;
        }
        
        // Read formula from file
        std::ifstream file(filepath);
        if (!file.is_open()) {
            result.error = true;
            result.error_msg = "Could not open file";
            delete theory;
            return result;
        }
        
        std::string formula;
        std::string line;
        while (std::getline(file, line)) {
            if (line.empty() || line[0] == '/' || line[0] == '#') {
                continue;  // Skip comments and empty lines
            }
            formula += line;
        }
        file.close();
        
        // Create SMT solver and initialize
        SMT_Solver solver(theory);
        
        // Suppress normal output during testing
        std::streambuf* oldCoutBuf = std::cout.rdbuf();
        std::ostringstream nullStream;
        std::cout.rdbuf(nullStream.rdbuf());
        
        // Time the solve
        auto start = std::chrono::high_resolution_clock::now();
        
        try {
            solver.initialize(formula);
            result.result = solver.solve();
        } catch (const std::exception& e) {
            // Restore cout before handling error
            std::cout.rdbuf(oldCoutBuf);
            result.error = true;
            result.error_msg = e.what();
            result.result = SolverResult::UNKNOWN;
            delete theory;
            return result;
        } catch (...) {
            // Restore cout before handling error
            std::cout.rdbuf(oldCoutBuf);
            result.error = true;
            result.error_msg = "Unknown exception or crash";
            result.result = SolverResult::UNKNOWN;
            delete theory;
            return result;
        }
        
        auto end = std::chrono::high_resolution_clock::now();
        
        // Restore cout
        std::cout.rdbuf(oldCoutBuf);
        
        std::chrono::duration<double, std::milli> duration = end - start;
        result.time_ms = duration.count();
        
        delete theory;
        
    } catch (const std::exception& e) {
        result.error = true;
        result.error_msg = e.what();
        result.result = SolverResult::UNKNOWN;
        result.time_ms = 0.0;
    }
    
    return result;
}

void saveResults(const std::vector<TestResult>& results, const std::string& output_file) {
    std::ofstream out(output_file);
    
    // Write header
    out << "Filename,Theory,Vars,Atoms,Clauses,Instance,Result,Time(ms),Error,ErrorMsg\n";
    
    // Write results
    for (const auto& res : results) {
        out << res.filename << ","
            << res.theory << ","
            << res.num_vars << ","
            << res.num_atoms << ","
            << res.num_clauses << ","
            << res.instance << ","
            << resultToString(res.result) << ","
            << res.time_ms << ","
            << (res.error ? "YES" : "NO") << ","
            << res.error_msg << "\n";
    }
    
    out.close();
    std::cout << "Results saved to: " << output_file << std::endl;
}

void printSummary(const std::vector<TestResult>& results) {
    std::cout << "\n=== TEST SUMMARY ===\n";
    std::cout << "Total tests: " << results.size() << "\n\n";
    
    // Group by theory
    std::map<std::string, std::vector<TestResult>> by_theory;
    for (const auto& res : results) {
        by_theory[res.theory].push_back(res);
    }
    
    for (const auto& [theory, theory_results] : by_theory) {
        std::cout << "Theory: " << theory << "\n";
        
        int sat_count = 0, unsat_count = 0, error_count = 0;
        double total_time = 0.0;
        
        for (const auto& res : theory_results) {
            if (res.error) {
                error_count++;
            } else if (res.result == SolverResult::SATISFIABLE) {
                sat_count++;
            } else if (res.result == SolverResult::UNSATISFIABLE) {
                unsat_count++;
            }
            total_time += res.time_ms;
        }
        
        std::cout << "  Tests: " << theory_results.size() << "\n";
        std::cout << "  SAT: " << sat_count << ", UNSAT: " << unsat_count;
        if (error_count > 0) {
            std::cout << ", ERRORS: " << error_count;
        }
        std::cout << "\n";
        std::cout << "  Avg time: " << (total_time / theory_results.size()) << " ms\n";
        std::cout << "  Total time: " << total_time << " ms\n\n";
    }
}

int main() {
    std::vector<TestResult> results;
    
    // Run small sample of experiments for each theory
    std::vector<std::string> patterns = {
        // Equality theory - smallest problems
        "experiments/equality_v2_a3_c3_1.txt",
        "experiments/equality_v2_a3_c3_2.txt",
        "experiments/equality_v2_a3_c3_3.txt",
        "experiments/equality_v3_a4_c5_1.txt",
        // Linear theory - smallest problems
        "experiments/linear_v2_a3_c3_1.txt",
        "experiments/linear_v2_a3_c3_2.txt",
        "experiments/linear_v2_a3_c3_3.txt",
        "experiments/linear_v3_a4_c5_1.txt",
        // String theory - smallest problems
        "experiments/strings_v2_a3_c3_1.txt",
        "experiments/strings_v2_a3_c3_2.txt",
        "experiments/strings_v2_a3_c3_3.txt",
        "experiments/strings_v3_a4_c5_1.txt"
    };
    
    std::cout << "=== Running Sample Experiments ===\n";
    std::cout << "Running " << patterns.size() << " tests...\n\n";
    
    int test_num = 1;
    for (const auto& filepath : patterns) {
        std::cout << "[" << test_num << "/" << patterns.size() << "] Testing: " << fs::path(filepath).filename().string() << " ... ";
        std::cout.flush();
        
        TestResult result = runTest(filepath);
        results.push_back(result);
        
        if (result.error) {
            std::cout << "ERROR: " << result.error_msg << "\n";
        } else {
            std::cout << resultToString(result.result) << " (" << result.time_ms << " ms)\n";
        }
        
        test_num++;
    }
    
    // Save results
    std::string results_file = "experiment_results.csv";
    saveResults(results, results_file);
    
    // Print summary
    printSummary(results);
    
    return 0;
}
