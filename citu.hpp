#pragma once
#include <string>
#include <vector>

struct Token {
    std::string kind, word;
    int line;
};
struct Symbol {
    std::string name;
    std::size_t depth;
    int line;
};
struct Result {
    std::string code;
    std::vector<Symbol> symbols;
    std::string mapping;
};
std::vector<Token> lex(const std::string& source);
Result parse(const std::vector<Token>& tokens, bool optimize=true);
