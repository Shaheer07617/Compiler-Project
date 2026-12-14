#include "semantic.hpp"
#include <stdexcept>
using namespace std;

[[noreturn]] static void error(const Token& t, const string& reason) {
    throw runtime_error("Semantic error on line "+to_string(t.line)+
                        ": '"+t.word+"' "+reason);
}
void SemanticAnalyzer::enter() { scopes.emplace_back(); }
void SemanticAnalyzer::leave() {
    for (const auto& item : scopes.back()) flow.initialized.erase(item.second);
    scopes.pop_back();
}
SemanticAnalyzer::Id SemanticAnalyzer::declare(const Token& t) {
    Id id = symbols.size();
    auto result = scopes.back().emplace(t.word,id);
    if (!result.second)
        error(t,"already declared in this block on line "+
              to_string(symbols[result.first->second].line));
    symbols.push_back({t.word,scopes.size(),t.line});
    return id;
}
SemanticAnalyzer::Id SemanticAnalyzer::resolve(const Token& t) const {
    for (auto it=scopes.rbegin(); it!=scopes.rend(); ++it) {
        auto found = it->find(t.word);
        if (found!=it->end()) return found->second;
    }
    error(t,"is not declared in this scope");
}
void SemanticAnalyzer::requireValue(Id id,const Token& t) const {
    if (flow.reachable && !flow.initialized.count(id))
        error(t,"may be read before initialization (declared on line "+
              to_string(symbols[id].line)+")");
}
void SemanticAnalyzer::read(const Token& t) {
    Id id = resolve(t);
    if (delaying) pending.emplace_back(id,t);
    else requireValue(id,t);
}
void SemanticAnalyzer::write(Id id) {
    if (!delaying) flow.initialized.insert(id);
}
void SemanticAnalyzer::merge(const Flow& first,const Flow& second) {
    // A branch that returns cannot reach the statement after the conditional.
    if (!first.reachable) { flow=second; return; }
    if (!second.reachable) { flow=first; return; }
    Flow both;
    for (Id id : first.initialized)
        if (second.initialized.count(id)) both.initialized.insert(id);
    flow=both;
}
// The update is written before the body, but executes after it. Bind its
// names now and check reads against the state at the end of the loop body.
void SemanticAnalyzer::startStep() { delaying=true; }
void SemanticAnalyzer::checkStep(const vector<pair<Id,Token>>& reads) const {
    for (const auto& item : reads) requireValue(item.first,item.second);
}
