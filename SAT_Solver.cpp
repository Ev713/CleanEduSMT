#include "SAT_Solver.h"
#include <iostream>
#include <algorithm>
#include <set>
#include <sstream>
#include <random>
#include <ctime>

SAT_Solver::SAT_Solver() : num_vars(0), current_level(0) {}

void SAT_Solver::setNumVars(int n) {
    num_vars = n;
    assignment.resize(n + 1, 0);        
    decision_level.resize(n + 1, -1);   
    antecedent.resize(n + 1, -1);       
    initWatchLists();
}

void SAT_Solver::initWatchLists() {
    watch_lists.clear();
    watch_lists.resize(2 * (num_vars + 1));
    
    for (size_t i = 0; i < clauses.size(); i++) {
        if (clauses[i].size() >= 1) {
            int idx0 = literalToIndex(clauses[i][0].var_id, clauses[i][0].is_pos);
            // Only add watch if the index is in bounds
            if (idx0 < (int)watch_lists.size()) {
                watch_lists[idx0].push_back(i);
            }
        }
        if (clauses[i].size() >= 2) {
            int idx1 = literalToIndex(clauses[i][1].var_id, clauses[i][1].is_pos);
            // Only add watch if the index is in bounds
            if (idx1 < (int)watch_lists.size()) {
                watch_lists[idx1].push_back(i);
            }
        }
        // Bug 3 fix: Enqueue existing unit clauses during initialization
        if (clauses[i].size() == 1 && clauses[i][0].var_id <= num_vars && assignment[clauses[i][0].var_id] == 0) {
            assignVariable(clauses[i][0].var_id, clauses[i][0].is_pos, 0, i);
        }
    }
}

int SAT_Solver::literalToIndex(int var_id, bool is_pos) const {
    return 2 * var_id + (is_pos ? 0 : 1);
}

void SAT_Solver::addClause(const Clause& c) {
    int clause_idx = clauses.size();
    clauses.push_back(c);
    
    // Bug 5 fix: Ensure num_vars is large enough, then explicitly register watches
    for (const auto& lit : c) {
        if (lit.var_id > num_vars) {
            setNumVars(lit.var_id);
            break;  // setNumVars calls initWatchLists, but continue to explicit registration
        }
    }
    
    // Register watches if watch_lists is initialized
    if (!watch_lists.empty() && c.size() >= 1) {
        int idx0 = literalToIndex(c[0].var_id, c[0].is_pos);
        if (idx0 < (int)watch_lists.size()) {
            watch_lists[idx0].push_back(clause_idx);
        }
    }
    if (!watch_lists.empty() && c.size() >= 2) {
        int idx1 = literalToIndex(c[1].var_id, c[1].is_pos);
        if (idx1 < (int)watch_lists.size()) {
            watch_lists[idx1].push_back(clause_idx);
        }
    }
    
    // CRITICAL: When adding clause from outside (theory conflict), completely reset solver state
    // Clear all assignments, trail, and propagation queue to start fresh
    for (int var = 1; var <= num_vars; var++) {
        assignment[var] = 0;
        decision_level[var] = -1;
        antecedent[var] = -1;
    }
    trail.clear();
    while (!propagation_queue.empty()) {
        propagation_queue.pop();
    }
    current_level = 0;
}

void SAT_Solver::assignVariable(int var_id, bool value, int level, int antecedent_clause) {
    assignment[var_id] = value ? 1 : -1;
    decision_level[var_id] = level;
    antecedent[var_id] = antecedent_clause;
    trail.push_back(var_id);  // Bug 1 fix: Record assignment order
    propagation_queue.push(var_id);
}

int SAT_Solver::evalLiteral(const Literal& lit) const {
    int val = assignment[lit.var_id];
    if (val == 0) return 0;
    bool lit_value = (lit.is_pos && val == 1) || (!lit.is_pos && val == -1);
    return lit_value ? 1 : -1;
}

int SAT_Solver::bcp() {
    while (!propagation_queue.empty()) {
        int var = propagation_queue.front();
        propagation_queue.pop();
        
        bool assigned_value = (assignment[var] == 1);
        int false_lit_idx = literalToIndex(var, !assigned_value);
        
        auto& watchers = watch_lists[false_lit_idx];
        size_t i = 0;
        while (i < watchers.size()) {
            int clause_idx = watchers[i];
            Clause& clause = clauses[clause_idx];
            
            // Make sure false literal is at position 0
            if (literalToIndex(clause[0].var_id, clause[0].is_pos) != false_lit_idx && clause.size() > 1) {
                std::swap(clause[0], clause[1]);
            }
            
            // If other watch (position 1) is true, clause is satisfied
            if (clause.size() > 1 && evalLiteral(clause[1]) == 1) {
                i++;
                continue;
            }
            
            // Try to find new watch
            bool found = false;
            for (size_t j = 2; j < clause.size(); j++) {
                if (evalLiteral(clause[j]) != -1) {
                    std::swap(clause[0], clause[j]);
                    int new_idx = literalToIndex(clause[0].var_id, clause[0].is_pos);
                    watch_lists[new_idx].push_back(clause_idx);
                    watchers[i] = watchers.back();
                    watchers.pop_back();
                    found = true;
                    break;
                }
            }
            
            if (found) continue;
            
            // No new watch - check unit/conflict
            if (clause.size() == 1) {
                if (evalLiteral(clause[0]) == -1) {
                    return clause_idx;  // Conflict
                } else if (evalLiteral(clause[0]) == 0) {
                    // Bug 4 fix: Propagate unassigned unit literal
                    assignVariable(clause[0].var_id, clause[0].is_pos, current_level, clause_idx);
                }
            } else if (evalLiteral(clause[1]) == -1) {
                return clause_idx;  // Conflict
            } else if (evalLiteral(clause[1]) == 0) {
                // Unit propagation
                assignVariable(clause[1].var_id, clause[1].is_pos, current_level, clause_idx);
            }
            
            i++;
        }
    }
    
    return -1;
}

int SAT_Solver::analyzeConflict(int conflict_clause, Clause& learned_clause) {
    if (current_level == 0) {
        return -1;
    }
    
    learned_clause.clear();
    std::set<int> seen;
    int counter = 0;
    int backtrack_level = 0;
    
    Clause to_resolve = clauses[conflict_clause];
    
    while (true) {
        for (const auto& lit : to_resolve) {
            int var = lit.var_id;
            if (seen.count(var)) continue;
            seen.insert(var);
            
            int lev = decision_level[var];
            if (lev == current_level) {
                counter++;
            } else if (lev > 0) {
                learned_clause.push_back({var, assignment[var] != 1});
                backtrack_level = std::max(backtrack_level, lev);
            }
        }
        
        if (counter == 1) break;
        
        // Bug 1 fix: Walk trail backwards to find most recent assignment at current level
        int next_var = -1;
        for (int i = (int)trail.size() - 1; i >= 0; i--) {
            int v = trail[i];
            if (seen.count(v) && decision_level[v] == current_level && antecedent[v] != -1) {
                next_var = v;
                break;
            }
        }
        
        if (next_var == -1) break;
        
        counter--;
        to_resolve = clauses[antecedent[next_var]];
    }
    
    // Bug 2 fix: Find UIP and insert at position 0 (watched position)
    int uip_var = -1;
    for (int i = (int)trail.size() - 1; i >= 0; i--) {
        int v = trail[i];
        if (seen.count(v) && decision_level[v] == current_level) {
            uip_var = v;
            break;
        }
    }
    
    if (uip_var != -1) {
        learned_clause.insert(learned_clause.begin(), {uip_var, assignment[uip_var] != 1});
    }
    
    return learned_clause.empty() ? 0 : backtrack_level;
}

void SAT_Solver::backtrack(int level) {
    // Bug 1 fix: Truncate trail and unassign variables
    while (!trail.empty() && decision_level[trail.back()] > level) {
        int var = trail.back();
        trail.pop_back();
        assignment[var] = 0;
        decision_level[var] = -1;
        antecedent[var] = -1;
    }
    current_level = level;
    while (!propagation_queue.empty()) {
        propagation_queue.pop();
    }
}

int SAT_Solver::decide() {
    for (int var = 1; var <= num_vars; var++) {
        if (assignment[var] == 0) {
            current_level++;
            // Simple heuristic: always try positive polarity first
            assignVariable(var, true, current_level, -1);
            return var;
        }
    }
    return 0;
}

bool SAT_Solver::allAssigned() const {
    for (int var = 1; var <= num_vars; var++) {
        if (assignment[var] == 0) return false;
    }
    return true;
}

SolverResult SAT_Solver::solve() {
    std::cout << "[SAT_Solver] Starting solve with " << clauses.size() 
              << " clauses and " << num_vars << " variables" << std::endl;
    
    // Initial BCP for unit clauses at level 0
    int initial_conflict = bcp();
    if (initial_conflict != -1) {
        std::cout << "[SAT_Solver] UNSATISFIABLE (initial conflict)" << std::endl;
        return SolverResult::UNSATISFIABLE;
    }
    
    while (true) {
        int conflict = bcp();
        
        if (conflict != -1) {
            std::cout << "[SAT_Solver] Conflict at clause " << conflict << " @level " << current_level << std::endl;
            
            if (current_level == 0) {
                std::cout << "[SAT_Solver] UNSATISFIABLE" << std::endl;
                return SolverResult::UNSATISFIABLE;
            }
            
            Clause learned;
            int backtrack_level = analyzeConflict(conflict, learned);
            
            if (backtrack_level < 0) {
                return SolverResult::UNSATISFIABLE;
            }
            
            std::cout << "[SAT_Solver] Learned clause (size=" << learned.size() 
                      << "), backtrack to " << backtrack_level << std::endl;
            
            addClause(learned);
            backtrack(backtrack_level);
            
            // Bug 2 fix: Explicitly assign UIP (now at position 0) after backtracking
            if (!learned.empty()) {
                const Literal& uip_lit = learned[0];
                assignVariable(uip_lit.var_id, uip_lit.is_pos, backtrack_level, clauses.size() - 1);
            }
            continue;
        }
        
        if (allAssigned()) {
            std::cout << "[SAT_Solver] SATISFIABLE" << std::endl;
            return SolverResult::SATISFIABLE;
        }
        
        int decided_var = decide();
        if (decided_var == 0) {
            if (allAssigned()) {
                return SolverResult::SATISFIABLE;
            }
            return SolverResult::UNKNOWN;
        }
        
        std::cout << "[SAT_Solver] Decision: var" << decided_var 
                  << "=" << (assignment[decided_var] == 1 ? "T" : "F") 
                  << " @" << current_level << std::endl;
    }
}

Assignment SAT_Solver::getAssignment() const {
    Assignment result;
    for (int var = 1; var <= num_vars; var++) {
        if (assignment[var] != 0) {
            result.push_back({var, assignment[var] == 1});
        }
    }
    return result;
}

void SAT_Solver::reset() {
    for (size_t i = 0; i < assignment.size(); i++) {
        assignment[i] = 0;
        decision_level[i] = -1;
        antecedent[i] = -1;
    }
    trail.clear();  // Bug 1 fix: Clear trail on reset
    current_level = 0;
    while (!propagation_queue.empty()) {
        propagation_queue.pop();
    }
    initWatchLists();
}

void SAT_Solver::clear() {
    clauses.clear();
    reset();
    num_vars = 0;
    watch_lists.clear();
}

std::string SAT_Solver::generateRandomFormula(const std::vector<std::string>& var_names,
                                               int num_clauses,
                                               int max_clause_size,
                                               unsigned int seed) {
    if (var_names.empty() || num_clauses <= 0) {
        return "";
    }
    
    std::mt19937 rng(seed == 0 ? static_cast<unsigned int>(std::time(nullptr)) : seed);
    std::uniform_int_distribution<int> var_dist(0, var_names.size() - 1);
    std::uniform_int_distribution<int> size_dist(1, max_clause_size);
    std::uniform_int_distribution<int> neg_dist(0, 1);
    
    std::ostringstream oss;
    
    for (int i = 0; i < num_clauses; i++) {
        if (i > 0) oss << " & ";
        oss << "(";
        
        int clause_size = size_dist(rng);
        for (int j = 0; j < clause_size; j++) {
            if (j > 0) oss << " | ";
            
            bool negated = neg_dist(rng) == 1;
            if (negated) oss << "~";
            
            oss << var_names[var_dist(rng)];
        }
        
        oss << ")";
    }
    
    return oss.str();
}
