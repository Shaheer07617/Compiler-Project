#pragma once
#include <charconv>
#include <string>
#include <unordered_map>

// Values are keyed by declaration ID, so shadowed names never alias.
// A boundary discards facts instead of guessing about loop iterations or joins.
class ConstantPropagation {
    std::unordered_map<std::size_t,std::string> known;
public:
    void boundary() { known.clear(); }
    void forget(std::size_t id) { known.erase(id); }
    void define(std::size_t id, const std::string& text) {
        forget(id);
        // Code Gen 2 writes negative folded constants as (-N).
        const char* begin=text.data();
        const char* end=begin+text.size();
        if (text.size()>3 && text[0]=='(' && text[1]=='-' && text.back()==')') {
            ++begin;
            --end;
        }
        int value;
        auto result=std::from_chars(begin,end,value);
        if (result.ec==std::errc{} && result.ptr==end) known[id]=text;
    }
    std::string read(std::size_t id,const std::string& fallback) const {
        auto it=known.find(id);
        return it==known.end() ? fallback : it->second;
    }
};
