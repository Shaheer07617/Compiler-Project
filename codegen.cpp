#include <optional>
#include <string_view>
#include <charconv>
#include <climits>
#include "codegen.hpp"
#include <stdexcept>
using namespace std;

void CodeGen::emit(const string& text) {
    source += string(4*depth,' ') + text + "\n";
    ++line;
}
void CodeGen::record(int at,const string& kind) {
    map += to_string(++serial)+"\t"+to_string(at)+"\t"+to_string(line)+"\t"+kind+"\n";
}
string CodeGen::variable(const string& id) { return "v_"+id; }
// Operands are complete expressions supplied by the parser, never string literals.
// Recognize only plain decimal integers and our own parenthesized negative results.
namespace {
optional<int> literal(string_view text) {
    if (text.size()>3 && text.substr(0,2)=="(-" && text.back()==')') {
        text.remove_prefix(1);
        text.remove_suffix(1);
    }
    int value;
    auto end=text.data()+text.size();
    auto result=from_chars(text.data(),end,value);
    if (result.ec!=errc{} || result.ptr!=end) return nullopt;
    return value;
}
optional<string> constant(long long value) {
    // Avoid emitting -2147483648 as a widened C++ literal.
    if (value < -INT_MAX || value > INT_MAX) return nullopt;
    return value<0 ? "("+to_string(value)+")" : to_string(value);
}
optional<string> fold(long long a,const string& op,long long b) {
    static_assert(sizeof(int)<=4, "Folding requires at most 32-bit int");
    if (op=="+") return constant(a+b);
    if (op=="-") return constant(a-b);
    if (op=="*") return constant(a*b);
    if (op=="/" && b!=0) return constant(a/b);
    if (op=="%" && b!=0) return constant(a%b);
    if (op=="==") return constant(a==b);
    if (op=="!=") return constant(a!=b);
    if (op=="<") return constant(a<b);
    if (op==">") return constant(a>b);
    if (op=="<=") return constant(a<=b);
    if (op==">=") return constant(a>=b);
    if (op=="&&") return constant(a && b);
    if (op=="||") return constant(a || b);
    return nullopt;
}
}
string CodeGen::unary(const string& op,const string& value) {
    if (optimize) {
        if (auto v=literal(value)) {
            if (auto result=constant(op=="!" ? !*v : -static_cast<long long>(*v)))
                return *result;
        }
    }
    return "("+op+value+")";
}
string CodeGen::binary(const string& a,const string& op,const string& b) {
    if (optimize) {
        auto x=literal(a), y=literal(b);
        if (x && y) {
            if (auto result=fold(*x,op,*y)) return *result;
        }
        // Only discard an operand when Citu itself skips it, or it is neutral.
        if (op=="&&" && x==0) return "0";
        if (op=="||" && x && *x!=0) return "1";
        if ((op=="+" || op=="-") && y==0) return a;
        if ((op=="*" || op=="/") && y==1) return a;
        if ((op=="+" && x==0) || (op=="*" && x==1)) return b;
    }
    return "("+a+" "+op+" "+b+")";
}
string CodeGen::assign(const string& id,const string& value) {
    return variable(id)+" = "+value;
}
void CodeGen::open(const string& kind,int at,const string& args) {
    if (kind!="main" && kind!="wrna") record(at,kind);
    if (kind=="main") emit("int main(void) {");
    else if (kind=="agar") emit("if ("+args+") {");
    else if (kind=="wrna") emit("else {");
    else if (kind=="jabtak") emit("while ("+args+") {");
    else if (kind=="for") emit("for ("+args+") {");
    else if (kind=="do") emit("do {");
    else throw logic_error("unknown block");
    ++depth;
}
void CodeGen::close(const string& test) {
    --depth;
    emit(test.empty() ? "}" : "} while ("+test+");");
}
void CodeGen::simple(const string& kind,int at,const string& value) {
    record(at,kind);
    if (kind=="int") emit(string(propagating ? "[[maybe_unused]] int " : "int ")+value+";");
    else if (kind=="assignment") emit(value+";");
    else if (kind=="return") emit("return "+value+";");
    else if (kind=="input") emit("if (!(std::cin >> "+variable(value)+")) return 1;");
    else throw logic_error("unknown statement");
}
void CodeGen::print(int at,const vector<string>& items) {
    record(at,"print");
    string text="std::cout";
    for (const auto& item:items) text+=" << "+item;
    emit(text+";");
}
