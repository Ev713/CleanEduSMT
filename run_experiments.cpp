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
#include <algorithm>
#include <map>
#include <sys/resource.h>
#include <sys/wait.h>
#include <unistd.h>
#include <fcntl.h>
#include <cstring>
#include <errno.h>
#include <thread>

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

TestResult runTestImpl(const std::string& filepath) {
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

static std::string sanitizeLine(const std::string &s) {
    std::string out = s;
    for (char &c : out) if (c == '\n' || c == '\r') c = ' ';
    return out;
}

// Run test in a forked process with time (seconds) and memory (MB) limits.
TestResult runTest(const std::string& filepath, int time_limit_sec = 10, size_t mem_limit_mb = 1024) {
    TestResult ret;
    // Fill basic filename/theory info so caller has context even on timeout
    std::string filename = fs::path(filepath).filename().string();
    parseFilename(filename, ret.theory, ret.num_vars, ret.num_atoms, ret.num_clauses, ret.instance);
    ret.filename = filename;

    int pipefd[2];
    if (pipe(pipefd) != 0) {
        ret.error = true;
        ret.error_msg = "pipe() failed: " + std::string(strerror(errno));
        return ret;
    }

    pid_t pid = fork();
    if (pid < 0) {
        close(pipefd[0]); close(pipefd[1]);
        ret.error = true;
        ret.error_msg = "fork() failed: " + std::string(strerror(errno));
        return ret;
    }

    if (pid == 0) {
        // Child
        close(pipefd[0]);

        // Apply memory limit (address space)
        struct rlimit rl;
        rl.rlim_cur = rl.rlim_max = (rlim_t)mem_limit_mb * 1024 * 1024;
        setrlimit(RLIMIT_AS, &rl);

        // Apply CPU time limit (seconds)
        rl.rlim_cur = rl.rlim_max = (rlim_t)time_limit_sec;
        setrlimit(RLIMIT_CPU, &rl);

        // Redirect child's stdout/stderr to /dev/null to avoid polluting parent's terminal
        int devnull = open("/dev/null", O_RDWR);
        if (devnull >= 0) {
            dup2(devnull, STDOUT_FILENO);
            dup2(devnull, STDERR_FILENO);
            close(devnull);
        }

        // Run actual test
        TestResult res = runTestImpl(filepath);

        // Serialize result into simple newline-separated fields
        std::ostringstream ss;
        ss << sanitizeLine(res.filename) << "\n"
           << sanitizeLine(res.theory) << "\n"
           << res.num_vars << "\n"
           << res.num_atoms << "\n"
           << res.num_clauses << "\n"
           << res.instance << "\n"
           << static_cast<int>(res.result) << "\n"
           << res.time_ms << "\n"
           << (res.error ? 1 : 0) << "\n"
           << sanitizeLine(res.error_msg) << "\n";

        std::string out = ss.str();
        const char *buf = out.c_str();
        size_t to_write = out.size();
        while (to_write > 0) {
            ssize_t w = write(pipefd[1], buf, to_write);
            if (w <= 0) break;
            to_write -= w;
            buf += w;
        }

        close(pipefd[1]);
        _exit(0);
    }

    // Parent
    close(pipefd[1]);
    std::string received;
    bool child_done = false;
    auto start = std::chrono::high_resolution_clock::now();
    int status = 0;
    while (true) {
        pid_t r = waitpid(pid, &status, WNOHANG);
        if (r == pid) {
            child_done = true;
        }

        // Read any available data from pipe
        char buf[4096];
        ssize_t nr = read(pipefd[0], buf, sizeof(buf));
        if (nr > 0) received.append(buf, buf + nr);

        if (child_done) break;

        auto now = std::chrono::high_resolution_clock::now();
        auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(now - start).count();
        if (elapsed > time_limit_sec + 1) {
            // timed out
            kill(pid, SIGKILL);
            waitpid(pid, &status, 0);
            ret.error = true;
            ret.error_msg = "Timed out after " + std::to_string(time_limit_sec) + "s";
            ret.time_ms = time_limit_sec * 1000.0;
            close(pipefd[0]);
            return ret;
        }

        // Sleep briefly
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
    }

    // Read remaining data
    while (true) {
        char buf[4096];
        ssize_t nr = read(pipefd[0], buf, sizeof(buf));
        if (nr <= 0) break;
        received.append(buf, buf + nr);
    }
    close(pipefd[0]);

    if (received.empty()) {
        // Child produced no output — likely killed by signal (memory or other)
        if (WIFSIGNALED(status)) {
            int sig = WTERMSIG(status);
            ret.error = true;
            if (sig == SIGKILL || sig == SIGXCPU) {
                ret.error_msg = "Killed (timeout or resource limit) signal=" + std::to_string(sig);
            } else {
                ret.error_msg = "Child terminated by signal " + std::to_string(sig);
            }
            ret.time_ms = time_limit_sec * 1000.0;
            return ret;
        }
        // Unknown empty case
        ret.error = true;
        ret.error_msg = "No output from child process";
        return ret;
    }

    // Parse received data robustly
    std::vector<std::string> lines;
    {
        std::istringstream in(received);
        std::string l;
        while (std::getline(in, l)) lines.push_back(l);
    }
    if (lines.size() < 10) {
        ret.error = true;
        std::string snippet = received.substr(0, 2000);
        ret.error_msg = "Failed to parse child output (lines=" + std::to_string(lines.size()) + ") raw=" + snippet;
        return ret;
    }

    try {
        ret.filename = lines[0];
        ret.theory = lines[1];
        ret.num_vars = std::stoi(lines[2]);
        ret.num_atoms = std::stoi(lines[3]);
        ret.num_clauses = std::stoi(lines[4]);
        ret.instance = std::stoi(lines[5]);
        ret.result = static_cast<SolverResult>(std::stoi(lines[6]));
        ret.time_ms = std::stod(lines[7]);
        ret.error = (std::stoi(lines[8]) != 0);
        ret.error_msg = lines[9];
    } catch (...) {
        ret.error = true;
        ret.error_msg = "Failed to parse child output (exception)";
    }

    return ret;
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
    // Configure per-theory limit: set to -1 to run all experiments
    const int PER_THEORY_LIMIT = -1; // -1 => no limit

    // Discover experiment files under experiments/ and group by theory
    std::map<std::string, std::vector<std::string>> files_by_theory;
    for (const auto& entry : fs::directory_iterator("experiments")) {
        if (!entry.is_regular_file()) continue;
        std::string name = entry.path().filename().string();
        // Expect filenames like: theory_v{...}_a{...}_c{...}_{i}.txt
        size_t underscore = name.find('_');
        if (underscore == std::string::npos) continue;
        std::string theory = name.substr(0, underscore);
        files_by_theory[theory].push_back(entry.path().string());
    }

    // Sort files for deterministic order and build patterns list in round-robin across theories
    for (auto& [theory, vec] : files_by_theory) {
        std::sort(vec.begin(), vec.end());
    }
    std::vector<std::string> patterns;
    // collect pointers to vectors to preserve theory order
    std::vector<std::vector<std::string>*> vecs;
    size_t max_rounds = 0;
    for (auto& [theory, vec] : files_by_theory) {
        vecs.push_back(&vec);
        size_t lim = (PER_THEORY_LIMIT >= 0) ? std::min<size_t>(vec.size(), static_cast<size_t>(PER_THEORY_LIMIT)) : vec.size();
        if (lim > max_rounds) max_rounds = lim;
    }
    for (size_t round = 0; round < max_rounds; ++round) {
        for (auto *pv : vecs) {
            if (pv->size() > round) {
                if (PER_THEORY_LIMIT >= 0 && round >= static_cast<size_t>(PER_THEORY_LIMIT)) continue;
                patterns.push_back((*pv)[round]);
            }
        }
    }

    std::cout << "=== Running Experiments (per-theory limit=" << PER_THEORY_LIMIT << ") ===\n";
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
