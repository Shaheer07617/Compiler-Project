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
string CodeGen::unary(const string& op,const string& value) {
    return "("+op+value+")";
}
string CodeGen::binary(const string& a,const string& op,const string& b) {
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
    if (kind=="int") emit("int "+value+";");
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
