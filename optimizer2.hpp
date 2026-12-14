#pragma once
#include "citu.hpp"
#include <vector>

// Mark complete statement ranges. Re-parse the retained stream to rebuild
// source mappings. Input tokens and the original declaration log stay intact.
class DeadCode {
    std::vector<bool> removed;
public:
    explicit DeadCode(std::size_t size) : removed(size,false) {}
    void discard(std::size_t first,std::size_t end) {
        for (auto i=first;i<end;++i) removed.at(i)=true;
    }
    std::vector<Token> apply(const std::vector<Token>& input) const {
        std::vector<Token> result;
        for (std::size_t i=0;i<input.size();++i)
            if (!removed[i]) result.push_back(input[i]);
        return result;
    }
};
