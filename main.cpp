#include "citu.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
using namespace std;
namespace fs = std::filesystem;

string quote(const string& word) {
    string result = "'";
    for (char c : word) {
        if (c=='\\' || c=='\'') result+='\\';
        if (c=='\t') result+="\\t";
        else result+=c;
    }
    return result+"'";
}
void save(const string& path,const string& data) {
    ofstream out(path);
    out << data;
    out.close();
    if (!out) throw runtime_error("Cannot write "+path);
}
int main(int argc,char** argv) {
    bool onlyLex = argc==3 && string(argv[1])=="--lex";
    bool baseline = argc==3 && string(argv[1])=="--no-opt";
    bool opt1 = argc==3 && string(argv[1])=="--opt1";
    bool opt2 = argc==3 && string(argv[1])=="--opt2";
    if (argc!=2 && !onlyLex && !baseline && !opt1 && !opt2) {
        cerr<<"Usage: ./citu [--lex|--no-opt|--opt1|--opt2] FILE.citu\n";
        return 2;
    }
    try {
        fs::path file = argv[argc-1];
        ifstream in(file);
        if (!in || !fs::is_regular_file(file)) throw runtime_error("Cannot read "+file.string());
        ostringstream source;
        source<<in.rdbuf();
        auto tokens = lex(source.str());
        ostringstream records;
        for (const auto& t : tokens)
            records<<"("<<quote(t.kind)<<", "<<quote(t.word)<<", "<<t.line<<")\n";
        string base = "build/"+file.stem().string();
        fs::create_directories("build");
        if (onlyLex) {
            save(base+".tokens",records.str());
            cout<<records.str();
            return 0;
        }
        if (baseline) base += ".raw";
        if (opt1) base += ".opt1";
        if (opt2) base += ".opt2";
        auto result = parse(tokens,baseline ? 0 : opt1 ? 2 : opt2 ? 3 : 1);
        ostringstream symbols;
        for (const auto& s : result.symbols)
            symbols<<"("<<quote(s.name)<<", "<<s.depth<<", "<<s.line<<")\n";
        save(base+".tokens",records.str());
        save(base+".symbols",symbols.str());
        save(base+".cpp",result.code);
        save(base+".map.tsv",result.mapping);
        cout<<"Parsing and semantic analysis successful: "<<tokens.size()<<" tokens including EOF, "
            <<result.symbols.size()<<" declarations\n";
    } catch (const exception& e) {
        cerr<<e.what()<<'\n';
        return 1;
    }
}
