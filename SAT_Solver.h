#pragma once

#include "common.h"
#include <vector>
#include <queue>

class SAT_Solver {
public:
    SAT_Solver();
    
    void setNumVars(int n);
    void addClause(const Clause& c);
    SolverResult solve();
    Assignment getAssignment() const;
    void reset();  // Clear assignments but keep clauses
    void clear();  // Clear everything

private:
    int num_vars;
    std::vector<Clause> clauses;
    std::vector<int> assignment;        // 1 = true, -1 = false, 0 = unassigned
    std::vector<int> decision_level;    // Decision level for each variable
    std::vector<int> antecedent;        // Clause that implied this assignment (-1 if decision)
    std::vector<int> trail;             // Bug 1 fix: Assignment trail for 1-UIP conflict analysis
    int current_level;
    std::queue<int> propagation_queue;
    
    // Two-watched literal data structures
    std::vector<std::vector<int>> watch_lists;  // watch_lists[literal_index] = list of clause indices
    
    void initWatchLists();
    int literalToIndex(int var_id, bool is_pos) const;
    void assignVariable(int var_id, bool value, int level, int antecedent_clause);
    int evalLiteral(const Literal& lit) const;
    int bcp();                                        // Returns -1 if no conflict, else conflict clause index
    int analyzeConflict(int conflict_clause, Clause& learned_clause);  // Returns backtrack level
    void backtrack(int level);
    int decide();
    bool allAssigned() const;
};
