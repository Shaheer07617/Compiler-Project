#pragma once
#include <string>
#include <vector>

// Each parsed statement generates one C++ statement or control header.
// Block terminators and compiler boilerplate have no statement record.
class CodeGen {
    bool optimize, propagating;
    std::string source = "#include <iostream>\n";
    std::string map = "statement\tcitu_line\tcpp_line\tkind\n";
    int depth = 0, line = 2, serial = 0;
    void emit(const std::string& text);
public:
    explicit CodeGen(int level=1) : optimize(level>0), propagating(level>=2) {}
    static std::string variable(const std::string& id);
    std::string unary(const std::string& op,const std::string& value);
    std::string binary(const std::string& a,const std::string& op,const std::string& b);
    static std::string assign(const std::string& id,const std::string& value);
    void open(const std::string& kind,int at,const std::string& args = "");
    void close(const std::string& test = "");
    void simple(const std::string& kind,int at,const std::string& value);
    void print(int at,const std::vector<std::string>& items);
    const std::string& code() const { return source; }
    const std::string& mapping() const { return map; }
private:
    void record(int at,const std::string& kind);
};
