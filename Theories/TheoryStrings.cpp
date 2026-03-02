#include "TheoryStrings.h"
#include <iostream>
#include <sstream>
#include <cctype>
#include <algorithm>
#include <random>
#include <ctime>

TheoryStrings::TheoryStrings() : fresh_counter(0) {}

TheoryStrings::~TheoryStrings() {}

void TheoryStrings::addLiteral(Literal lit) {
    current_literals.push_back(lit);
}

SolverResult TheoryStrings::check() {
    // Step 1: Initialize worklist from active positive equations
    worklist.clear();
    solved_vars.clear();
    free_vars.clear();
    uf_parent.clear();
    var_meta.clear();
    fresh_counter = 0;
    
    // Collect all positive (non-negated) equations
    for (const auto& lit : current_literals) {
        auto it = registered_equations.find(lit.var_id);
        if (it != registered_equations.end() && lit.is_pos) {
            WordEquation eq = it->second;
            eq.is_negated = false;
            worklist.push_back(eq);
        }
    }
    
    // Step 2: Initialize var_meta for all original variables
    std::set<std::string> all_vars;
    for (const auto& eq : worklist) {
        for (const auto& term : eq.lhs) {
            if (term.isVariable()) all_vars.insert(term.value);
        }
        for (const auto& term : eq.rhs) {
            if (term.isVariable()) all_vars.insert(term.value);
        }
    }
    
    for (const auto& v : all_vars) {
        var_meta[v] = VarMeta(v, v);  // VAR(v) = v, inducer = v
    }
    
    // Step 3: Run reduction algorithm
    SolverResult result = reduce_all();
    
    if (result == SolverResult::UNSATISFIABLE) {
        // Build conflict core from active positive literals
        conflict_core.clear();
        for (const auto& lit : current_literals) {
            if (lit.is_pos) {
                conflict_core.push_back(lit);
            }
        }
        return SolverResult::UNSATISFIABLE;
    }
    
    if (result == SolverResult::UNKNOWN) {
        return SolverResult::UNKNOWN;
    }
    
    // Step 4: Verify against negated equations
    for (const auto& lit : current_literals) {
        auto it = registered_equations.find(lit.var_id);
        if (it != registered_equations.end() && !lit.is_pos) {
            // This is a negated equation (disequality)
            std::string lhs_val = evaluateWord(it->second.lhs, solved_vars);
            std::string rhs_val = evaluateWord(it->second.rhs, solved_vars);
            
            if (lhs_val == rhs_val) {
                // Disequality violated
                conflict_core.clear();
                conflict_core.push_back(Literal{lit.var_id, false});
                return SolverResult::UNSATISFIABLE;
            }
        }
    }
    
    return SolverResult::SATISFIABLE;
}

std::vector<Literal> TheoryStrings::explain() {
    return conflict_core;
}

void TheoryStrings::reset() {
    current_literals.clear();
    conflict_core.clear();
    worklist.clear();
    solved_vars.clear();
    free_vars.clear();
    uf_parent.clear();
    var_meta.clear();
}

std::vector<Literal> TheoryStrings::propagate() {
    return {};
}

// ===== Main Algorithm Functions =====

SolverResult TheoryStrings::reduce_all() {
    while (!worklist.empty()) {
        WordEquation eq = worklist.front();
        worklist.erase(worklist.begin());
        
        ReductionResult res = reduce(eq.lhs, eq.rhs);
        
        if (res == CONFLICT) {
            return SolverResult::UNSATISFIABLE;
        }
    }
    
    // After worklist is empty, identify and assign free variables
    identifyFreeVars();
    assignFreeVars();
    
    return SolverResult::SATISFIABLE;
}

TheoryStrings::ReductionResult TheoryStrings::reduce(Word lhs, Word rhs) {
    // Flatten both sides
    lhs = flatten(lhs);
    rhs = flatten(rhs);
    
    // Empty equation check
    if (wordIsEmpty(lhs) && wordIsEmpty(rhs)) {
        return DONE;
    }
    
    // Check if one side is empty and other is a single variable
    std::string var_name;
    if (wordIsEmpty(rhs) && wordIsSingleVar(lhs, var_name)) {
        if (solved_vars.count(var_name) && !solved_vars[var_name].empty()) {
            return CONFLICT;
        }
        solved_vars[var_name] = "";
        propagateConcretization(var_name, "");
        return PROGRESS;
    }
    
    if (wordIsEmpty(lhs) && wordIsSingleVar(rhs, var_name)) {
        if (solved_vars.count(var_name) && !solved_vars[var_name].empty()) {
            return CONFLICT;
        }
        solved_vars[var_name] = "";
        propagateConcretization(var_name, "");
        return PROGRESS;
    }
    
    // If one side is empty but other has multiple terms, each term must be empty
    if (wordIsEmpty(rhs) && !lhs.empty()) {
        // All variables in lhs must be empty
        for (const auto& term : lhs) {
            if (term.isConstant()) {
                if (!term.value.empty()) {
                    return CONFLICT;  // Non-empty constant can't equal empty
                }
            } else {
                // Variable must be empty
                worklist.push_back(WordEquation(-1, false, wordFromVariable(term.value), Word()));
            }
        }
        return PROGRESS;
    }
    
    if (wordIsEmpty(lhs) && !rhs.empty()) {
        // All variables in rhs must be empty
        for (const auto& term : rhs) {
            if (term.isConstant()) {
                if (!term.value.empty()) {
                    return CONFLICT;
                }
            } else {
                worklist.push_back(WordEquation(-1, false, wordFromVariable(term.value), Word()));
            }
        }
        return PROGRESS;
    }
    
    // Step 1: HEAD-CONST-RMV
    if (!lhs.empty() && lhs[0].isConstant() && 
        !rhs.empty() && rhs[0].isConstant()) {
        
        std::string s1 = lhs[0].value;
        std::string s2 = rhs[0].value;
        std::string prefix = commonPrefix(s1, s2);
        
        if (prefix.empty()) {
            return CONFLICT;  // No common prefix
        }
        
        // Remove prefix from both sides
        Word new_lhs = lhs;
        Word new_rhs = rhs;
        
        if (prefix == s1) {
            // s1 fully consumed
            new_lhs.erase(new_lhs.begin());
        } else {
            new_lhs[0].value = s1.substr(prefix.length());
        }
        
        if (prefix == s2) {
            // s2 fully consumed
            new_rhs.erase(new_rhs.begin());
        } else {
            new_rhs[0].value = s2.substr(prefix.length());
        }
        
        worklist.push_back(WordEquation(-1, false, flatten(new_lhs), flatten(new_rhs)));
        return PROGRESS;
    }
    
    // Step 2: TAIL-CONST-RMV
    if (!lhs.empty() && lhs.back().isConstant() && 
        !rhs.empty() && rhs.back().isConstant()) {
        
        std::string s1 = lhs.back().value;
        std::string s2 = rhs.back().value;
        std::string suffix = commonSuffix(s1, s2);
        
        if (suffix.empty()) {
            return CONFLICT;
        }
        
        Word new_lhs = lhs;
        Word new_rhs = rhs;
        
        if (suffix == s1) {
            new_lhs.pop_back();
        } else {
            new_lhs.back().value = s1.substr(0, s1.length() - suffix.length());
        }
        
        if (suffix == s2) {
            new_rhs.pop_back();
        } else {
            new_rhs.back().value = s2.substr(0, s2.length() - suffix.length());
        }
        
        worklist.push_back(WordEquation(-1, false, flatten(new_lhs), flatten(new_rhs)));
        return PROGRESS;
    }
    
    // Step 3: CONCRETIZE
    std::string const_val;
    
    if (wordIsSingleVar(lhs, var_name) && wordIsSingleConst(rhs, const_val)) {
        if (solved_vars.count(var_name) && solved_vars[var_name] != const_val) {
            return CONFLICT;
        }
        solved_vars[var_name] = const_val;
        propagateConcretization(var_name, const_val);
        return PROGRESS;
    }
    
    if (wordIsSingleConst(lhs, const_val) && wordIsSingleVar(rhs, var_name)) {
        if (solved_vars.count(var_name) && solved_vars[var_name] != const_val) {
            return CONFLICT;
        }
        solved_vars[var_name] = const_val;
        propagateConcretization(var_name, const_val);
        return PROGRESS;
    }
    
    // Step 4: SPLIT
    // After constant removal, check if lhs starts with variable
    if (!lhs.empty() && lhs[0].isVariable()) {
        std::string x1 = lhs[0].value;
        Word y1(lhs.begin() + 1, lhs.end());
        Word y2 = rhs;
        
        auto splits = split(y2);
        
        for (const auto& s : splits) {
            if (admissible(x1, s.head)) {
                // Create equations: x1 = Yh, Y1 = Yt, plus constraint
                worklist.push_back(WordEquation(-1, false, wordFromVariable(x1), s.head));
                worklist.push_back(WordEquation(-1, false, y1, s.tail));
                
                if (s.constraint.var_id != -2) {  // -2 means no constraint
                    worklist.push_back(s.constraint);
                }
                
                return PROGRESS;
            }
        }
        
        // All splits inadmissible
        return CONFLICT;  // Changed from UNKNOWN - treat as conflict for simplicity
    }
    
    // Symmetric: if rhs starts with variable
    if (!rhs.empty() && rhs[0].isVariable()) {
        std::string x1 = rhs[0].value;
        Word y1(rhs.begin() + 1, rhs.end());
        Word y2 = lhs;
        
        auto splits = split(y2);
        
        for (const auto& s : splits) {
            if (admissible(x1, s.head)) {
                worklist.push_back(WordEquation(-1, false, wordFromVariable(x1), s.head));
                worklist.push_back(WordEquation(-1, false, y1, s.tail));
                
                if (s.constraint.var_id != -2) {
                    worklist.push_back(s.constraint);
                }
                
                return PROGRESS;
            }
        }
        
        return CONFLICT;
    }
    
    return DONE;
}

std::vector<TheoryStrings::SplitOption> TheoryStrings::split(const Word& w) {
    return recSplit(Word(), w);
}

std::vector<TheoryStrings::SplitOption> TheoryStrings::recSplit(const Word& left, const Word& right) {
    std::vector<SplitOption> results;
    
    if (right.empty()) {
        return results;  // Base case
    }
    
    StringTerm head = right[0];
    Word tail(right.begin() + 1, right.end());
    
    if (head.isConstant()) {
        std::string s = head.value;
        
        // Split at every position
        for (size_t i = 0; i <= s.length(); i++) {
            std::string sh = s.substr(0, i);
            std::string st = s.substr(i);
            
            Word yh = left;
            if (!sh.empty()) {
                yh.push_back(StringTerm(StringTerm::CONSTANT, sh));
            }
            yh = flatten(yh);
            
            Word yt;
            if (!st.empty()) {
                yt.push_back(StringTerm(StringTerm::CONSTANT, st));
            }
            yt = concat(yt, tail);
            yt = flatten(yt);
            
            // No constraint for constant splits
            results.push_back(SplitOption(yh, yt, WordEquation(-2, false, Word(), Word())));
        }
        
        // Recurse: move all of s to left
        Word new_left = left;
        new_left.push_back(head);
        auto more = recSplit(new_left, tail);
        results.insert(results.end(), more.begin(), more.end());
        
    } else if (head.isVariable()) {
        std::string y = head.value;
        
        // Split y into y1·y2
        std::string y1 = freshVar(y, y);  // Will be updated by caller
        std::string y2 = freshVar(y, y);
        
        Word yh = left;
        yh.push_back(StringTerm(StringTerm::VARIABLE, y1));
        
        Word yt;
        yt.push_back(StringTerm(StringTerm::VARIABLE, y2));
        yt = concat(yt, tail);
        
        // Constraint: y1·y2 = y
        Word y_concat;
        y_concat.push_back(StringTerm(StringTerm::VARIABLE, y1));
        y_concat.push_back(StringTerm(StringTerm::VARIABLE, y2));
        
        WordEquation constraint(-1, false, y_concat, wordFromVariable(y));
        results.push_back(SplitOption(yh, yt, constraint));
        
        // Recurse: move all of y to left (don't split)
        Word new_left = left;
        new_left.push_back(head);
        auto more = recSplit(new_left, tail);
        results.insert(results.end(), more.begin(), more.end());
    }
    
    return results;
}

bool TheoryStrings::admissible(const std::string& x_var, const Word& yh) {
    if (var_meta.find(x_var) == var_meta.end()) {
        return true;  // Unknown variable, allow
    }
    
    std::string x_original = var_meta[x_var].original;
    
    for (const auto& term : yh) {
        if (term.isVariable()) {
            std::string y = term.value;
            if (var_meta.find(y) != var_meta.end()) {
                if (var_meta[y].original == x_original) {
                    // x is trying to cut a fragment of itself
                    return false;
                }
            }
        }
    }
    
    return true;
}

std::string TheoryStrings::freshVar(const std::string& y, const std::string& inducer) {
    std::string name = y + "_" + std::to_string(fresh_counter++);
    
    if (var_meta.find(y) != var_meta.end()) {
        var_meta[name].original = var_meta[y].original;
    } else {
        var_meta[name].original = y;
    }
    
    var_meta[name].split_inducer = inducer;
    
    return name;
}

void TheoryStrings::propagateConcretization(const std::string& var, const std::string& value) {
    // Substitute var with constant value in all worklist equations
    Word constant_word = wordFromConstant(value);
    
    for (auto& eq : worklist) {
        eq.lhs = substituteVar(eq.lhs, var, constant_word);
        eq.rhs = substituteVar(eq.rhs, var, constant_word);
        eq.lhs = flatten(eq.lhs);
        eq.rhs = flatten(eq.rhs);
    }
}

void TheoryStrings::identifyFreeVars() {
    // Any variable not in solved_vars is potentially free
    // Collect all variables from original equations
    std::set<std::string> all_vars;
    
    for (const auto& eq : registered_equations) {
        for (const auto& term : eq.second.lhs) {
            if (term.isVariable()) all_vars.insert(term.value);
        }
        for (const auto& term : eq.second.rhs) {
            if (term.isVariable()) all_vars.insert(term.value);
        }
    }
    
    for (const auto& v : all_vars) {
        if (solved_vars.find(v) == solved_vars.end()) {
            free_vars.insert(v);
        }
    }
}

void TheoryStrings::assignFreeVars() {
    for (const auto& v : free_vars) {
        solved_vars[v] = "";  // Assign empty string
    }
}

std::string TheoryStrings::uf_find(const std::string& key) {
    if (uf_parent.find(key) == uf_parent.end()) {
        uf_parent[key] = key;
        return key;
    }
    
    if (uf_parent[key] != key) {
        uf_parent[key] = uf_find(uf_parent[key]);  // Path compression
    }
    
    return uf_parent[key];
}

void TheoryStrings::uf_union(const std::string& a, const std::string& b) {
    std::string root_a = uf_find(a);
    std::string root_b = uf_find(b);
    
    if (root_a != root_b) {
        uf_parent[root_a] = root_b;
    }
}

// ===== Helper Functions =====

TheoryStrings::Word TheoryStrings::flatten(const Word& w) {
    Word result;
    
    for (const auto& term : w) {
        if (term.isConstant()) {
            if (!result.empty() && result.back().isConstant()) {
                // Merge with previous constant
                result.back().value += term.value;
            } else {
                result.push_back(term);
            }
        } else {
            result.push_back(term);
        }
    }
    
    // Remove empty constants
    result.erase(std::remove_if(result.begin(), result.end(),
        [](const StringTerm& t) { return t.isConstant() && t.value.empty(); }),
        result.end());
    
    return result;
}

std::string TheoryStrings::wordKey(const Word& w) const {
    return wordToString(w);
}

std::string TheoryStrings::evaluateWord(const Word& w, const std::map<std::string, std::string>& assignments) const {
    std::string result;
    
    for (const auto& term : w) {
        if (term.isConstant()) {
            result += term.value;
        } else {
            // Variable
            auto it = assignments.find(term.value);
            if (it != assignments.end()) {
                result += it->second;
            } else {
                // Unassigned variable - use empty string
                // result += "";
            }
        }
    }
    
    return result;
}

TheoryStrings::Word TheoryStrings::substituteVar(const Word& w, const std::string& var, const Word& replacement) {
    Word result;
    
    for (const auto& term : w) {
        if (term.isVariable() && term.value == var) {
            // Replace with the replacement word
            result.insert(result.end(), replacement.begin(), replacement.end());
        } else {
            result.push_back(term);
        }
    }
    
    return result;
}

TheoryStrings::Word TheoryStrings::wordFromConstant(const std::string& s) {
    if (s.empty()) {
        return Word();
    }
    Word w;
    w.push_back(StringTerm(StringTerm::CONSTANT, s));
    return w;
}

TheoryStrings::Word TheoryStrings::wordFromVariable(const std::string& v) {
    Word w;
    w.push_back(StringTerm(StringTerm::VARIABLE, v));
    return w;
}

TheoryStrings::Word TheoryStrings::concat(const Word& a, const Word& b) {
    Word result = a;
    result.insert(result.end(), b.begin(), b.end());
    return result;
}

bool TheoryStrings::wordIsEmpty(const Word& w) const {
    return w.empty();
}

bool TheoryStrings::wordIsSingleVar(const Word& w, std::string& varname) const {
    if (w.size() == 1 && w[0].isVariable()) {
        varname = w[0].value;
        return true;
    }
    return false;
}

bool TheoryStrings::wordIsSingleConst(const Word& w, std::string& constval) const {
    if (w.size() == 1 && w[0].isConstant()) {
        constval = w[0].value;
        return true;
    }
    return false;
}

std::string TheoryStrings::commonPrefix(const std::string& s1, const std::string& s2) const {
    size_t i = 0;
    while (i < s1.length() && i < s2.length() && s1[i] == s2[i]) {
        i++;
    }
    return s1.substr(0, i);
}

std::string TheoryStrings::commonSuffix(const std::string& s1, const std::string& s2) const {
    size_t i = 0;
    while (i < s1.length() && i < s2.length() && 
           s1[s1.length() - 1 - i] == s2[s2.length() - 1 - i]) {
        i++;
    }
    if (i == 0) return "";
    return s1.substr(s1.length() - i);
}

// ===== Parsing Functions =====

TheoryAtom TheoryStrings::parseAtom(const std::string& atom_str, int var_id) {
    TheoryAtom atom;
    atom.var_id = var_id;
    atom.formula = atom_str;
    
    try {
        auto [lhs, rhs] = parseWordEquation(atom_str);
        
        WordEquation eq(var_id, false, lhs, rhs);
        registered_equations[var_id] = eq;
        
        std::cout << "[TheoryStrings] Parsed equation (var" << var_id << "): "
                  << wordToString(lhs) << " = " << wordToString(rhs) << std::endl;
    } catch (const std::exception& e) {
        std::cerr << "[TheoryStrings] Parse error: " << e.what() << std::endl;
    }
    
    return atom;
}

std::vector<TheoryStrings::WordEquation> TheoryStrings::getEquations() const {
    std::vector<WordEquation> active_equations;
    
    for (const auto& lit : current_literals) {
        auto it = registered_equations.find(lit.var_id);
        if (it != registered_equations.end()) {
            WordEquation eq = it->second;
            eq.is_negated = !lit.is_pos;
            active_equations.push_back(eq);
        }
    }
    
    return active_equations;
}

void TheoryStrings::printState() const {
    std::cout << "[TheoryStrings] Current active equations:" << std::endl;
    
    auto active = getEquations();
    if (active.empty()) {
        std::cout << "  (none)" << std::endl;
        return;
    }
    
    for (const auto& eq : active) {
        std::cout << "  var" << eq.var_id << ": ";
        if (eq.is_negated) {
            std::cout << "NOT(";
        }
        std::cout << wordToString(eq.lhs) << " = " << wordToString(eq.rhs);
        if (eq.is_negated) {
            std::cout << ")";
        }
        std::cout << std::endl;
    }
}

std::pair<TheoryStrings::Word, TheoryStrings::Word> 
TheoryStrings::parseWordEquation(const std::string& equation_str) {
    size_t eq_pos = equation_str.find('=');
    if (eq_pos == std::string::npos) {
        throw std::runtime_error("No '=' found in equation: " + equation_str);
    }
    
    std::string lhs_str = equation_str.substr(0, eq_pos);
    std::string rhs_str = equation_str.substr(eq_pos + 1);
    
    Word lhs = parseWord(lhs_str);
    Word rhs = parseWord(rhs_str);
    
    return {lhs, rhs};
}

TheoryStrings::Word TheoryStrings::parseWord(const std::string& word_str) {
    Word word;
    
    size_t i = 0;
    while (i < word_str.length()) {
        while (i < word_str.length() && std::isspace(word_str[i])) {
            i++;
        }
        
        if (i >= word_str.length()) break;
        
        if (word_str[i] == '"') {
            size_t start = i + 1;
            i++;
            while (i < word_str.length() && word_str[i] != '"') {
                i++;
            }
            if (i >= word_str.length()) {
                throw std::runtime_error("Unterminated string constant");
            }
            
            std::string constant = word_str.substr(start, i - start);
            word.push_back(StringTerm(StringTerm::CONSTANT, constant));
            i++;
        }
        else if (std::isalpha(word_str[i]) || word_str[i] == '_') {
            size_t start = i;
            while (i < word_str.length() && 
                   (std::isalnum(word_str[i]) || word_str[i] == '_')) {
                i++;
            }
            
            std::string variable = word_str.substr(start, i - start);
            word.push_back(StringTerm(StringTerm::VARIABLE, variable));
        }
        else if (word_str[i] == '+') {
            i++;
        }
        else {
            i++;
        }
    }
    
    return word;
}

std::string TheoryStrings::wordToString(const Word& word) const {
    if (word.empty()) {
        return "ε";
    }
    
    std::ostringstream oss;
    for (size_t i = 0; i < word.size(); i++) {
        if (i > 0) {
            oss << " · ";
        }
        
        const StringTerm& term = word[i];
        if (term.isConstant()) {
            oss << "\"" << term.value << "\"";
        } else {
            oss << term.value;
        }
    }
    
    return oss.str();
}

std::string TheoryStrings::generateRandomFormula(const std::vector<std::string>& var_names,
                                                  int num_equations,
                                                  int max_terms_per_side,
                                                  int max_constant_length,
                                                  unsigned int seed) {
    if (var_names.empty() || num_equations <= 0) {
        return "";
    }
    
    std::mt19937 rng(seed == 0 ? static_cast<unsigned int>(std::time(nullptr)) : seed);
    std::uniform_int_distribution<int> var_dist(0, var_names.size() - 1);
    std::uniform_int_distribution<int> terms_dist(1, max_terms_per_side);
    std::uniform_int_distribution<int> len_dist(0, max_constant_length);
    std::uniform_int_distribution<int> char_dist('a', 'z');
    std::uniform_int_distribution<int> term_type(0, 1); // 0 = variable, 1 = constant
    
    std::ostringstream oss;
    
    for (int i = 0; i < num_equations; i++) {
        if (i > 0) oss << " & ";
        
        // Generate left side
        int lhs_terms = terms_dist(rng);
        for (int j = 0; j < lhs_terms; j++) {
            if (j > 0) oss << "+";
            
            if (term_type(rng) == 0 || j == 0) {
                // Variable
                oss << var_names[var_dist(rng)];
            } else {
                // Constant
                int len = len_dist(rng);
                oss << "\"";
                for (int k = 0; k < len; k++) {
                    oss << static_cast<char>(char_dist(rng));
                }
                oss << "\"";
            }
        }
        
        oss << "=";
        
        // Generate right side
        int rhs_terms = terms_dist(rng);
        for (int j = 0; j < rhs_terms; j++) {
            if (j > 0) oss << "+";
            
            if (term_type(rng) == 0 || j == 0) {
                // Variable
                oss << var_names[var_dist(rng)];
            } else {
                // Constant
                int len = len_dist(rng);
                oss << "\"";
                for (int k = 0; k < len; k++) {
                    oss << static_cast<char>(char_dist(rng));
                }
                oss << "\"";
            }
        }
    }
    
    return oss.str();
}
