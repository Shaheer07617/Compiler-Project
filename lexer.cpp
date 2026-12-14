#include "citu.hpp"
#include <stdexcept>
#include <unordered_map>
#include <unordered_set>
using namespace std;

static bool letter(char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_';
}
static bool digit(char c) { return c >= '0' && c <= '9'; }

vector<Token> lex(const string& s) {
    static const unordered_set<string> keywords = {
        "int","main","shru","khtm","agar","wrna","jabtak","for","do","input","print","return"
    };
    static const unordered_map<string,string> aliases = {
        {"asal","main"},{"karo","do"},{"wapas","return"},{"parho","input"},
        {"aur","&&"},{"ya","||"},{"nahi","!"}
    };
    static const unordered_set<string> pairs = {"==","!=","<=",">=","&&","||"};
    vector<Token> tokens;
    int line = 1;
    auto error = [&](string msg) {
        throw runtime_error("Lexical error on line "+to_string(line)+": "+msg);
    };
    for (size_t i=0; i<s.size();) {
        char c = s[i];
        if (string(" \t\r\n\v\f").find(c)!=string::npos) {
            if (c=='\n') ++line;
            ++i;
            continue;
        }
        if (s.compare(i,2,"//")==0) {
            while (i<s.size() && s[i]!='\n') ++i;
            continue;
        }
        size_t start = i++;
        string kind;
        if (letter(c)) {
            while (i<s.size() && (letter(s[i]) || digit(s[i]))) ++i;
            string word = s.substr(start,i-start);
            if (aliases.count(word)) word = aliases.at(word);
            kind = keywords.count(word) ? "KW" : (letter(word[0]) ? "ID" : "OP");
            tokens.push_back({kind,word,line});
            continue;
        }
        if (digit(c)) {
            while (i<s.size() && digit(s[i])) ++i;
            if (c=='0' && i-start>1) error("leading zero");
            kind = "NUM";
        } else if (c=='"') {
            while (i<s.size() && s[i]!='"') {
                if (s[i]=='\r' || s[i]=='\n' || s[i]=='\0') error("invalid string");
                if (s[i]=='\\') {
                    ++i;
                    if (i==s.size() || string("nt\"\\").find(s[i])==string::npos)
                        error("invalid escape sequence");
                }
                ++i;
            }
            if (i==s.size()) error("unterminated string");
            ++i;
            kind = "STR";
        } else if (pairs.count(s.substr(start,2))) {
            ++i; // Prefer a two-character operator over its prefix.
            kind = "OP";
        } else if (string("+-*/%<>!").find(c)!=string::npos) kind = "OP";
        else if (string("()=;,").find(c)!=string::npos) kind = "SYM";
        else error(string("unexpected character ")+c);
        tokens.push_back({kind,s.substr(start,i-start),line});
    }
    tokens.push_back({"EOF","<end>",line});
    return tokens;
}
