#pragma once
#include <string>
#include <vector>

struct Token {
    std::string kind, word;
    int line;
};
std::vector<Token> lex(const std::string& source);
