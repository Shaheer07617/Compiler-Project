#pragma once
#include "citu.hpp"
#include <unordered_map>
#include <unordered_set>

// Each declaration gets its own ID, even when two names have the same spelling.
class SemanticAnalyzer {
public:
    using Id = std::size_t;
    struct Flow {
        std::unordered_set<Id> initialized;
        bool reachable = true;
    };
    Flow flow;
    std::vector<Symbol> symbols;

    void enter();
    void leave();
    Id declare(const Token& t);
    Id resolve(const Token& t) const;
    void read(const Token& t);
    void write(Id id);
    void merge(const Flow& first, const Flow& second);
    void startStep();
    auto finishStep() { delaying=false; auto reads=pending; pending.clear(); return reads; }
    void checkStep(const std::vector<std::pair<Id,Token>>& reads) const;
private:
    std::vector<std::unordered_map<std::string,Id>> scopes;
    bool delaying = false;
    std::vector<std::pair<Id,Token>> pending;
    void requireValue(Id id, const Token& t) const;
};
