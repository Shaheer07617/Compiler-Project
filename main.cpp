#include "linker.hpp"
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
    auto usage=[] {
        cerr<<"Usage: ./citu [--lex|--object|--exe] [--no-opt|--opt1|--opt2] FILE.citu\n"
            <<"       ./citu --link build/NAME.o\n";
        return 2;
    };
    if (argc<2) return usage();
    string mode, opt;
    for (int i=1; i<argc-1; ++i) {
        string arg=argv[i];
        if (mode.empty() && (arg=="--lex" || arg=="--object" || arg=="--exe" || arg=="--link"))
            mode=arg;
        else if (opt.empty() && (arg=="--no-opt" || arg=="--opt1" || arg=="--opt2"))
            opt=arg;
        else return usage();
    }
    if ((mode=="--lex" || mode=="--link") && !opt.empty()) return usage();
    bool onlyLex=mode=="--lex";
    bool baseline=opt=="--no-opt", opt1=opt=="--opt1", opt2=opt=="--opt2";
    try {
        fs::path file = argv[argc-1];
        if (mode=="--link") {
            if (file.extension()!=".o" || file.parent_path()!="build") return usage();
            auto target=file.stem();
            if (target=="." || target==".." || target.extension()==".citu") return usage();
            native::linkExecutable((file.parent_path()/target).string());
            return 0;
        }
        if (file.extension()!=".citu" || file.stem()==".." || file.stem()==".") return usage();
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
        if (mode=="--object" || mode=="--exe") native::compileObject(base);
        if (mode=="--exe") native::linkExecutable(base);
    } catch (const exception& e) {
        cerr<<e.what()<<'\n';
        return 1;
    }
}
