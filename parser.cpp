#include "citu.hpp"
#include <sstream>
#include <stdexcept>
#include <unordered_map>
#include <unordered_set>
using namespace std;

class Parser {
    const vector<Token>& tokens;
    size_t pos = 0;
    vector<unordered_set<string>> scopes;
    vector<Symbol> symbols;

    const Token& current() const { return tokens.at(pos); }
    [[noreturn]] void fail(string reason, string phase="Syntax") const {
        throw runtime_error(phase+" error on line "+to_string(current().line)+
                            ": "+reason+", found '"+current().word+"'");
    }
    bool accept(const string& word) {
        if (current().word!=word) return false;
        ++pos;
        return true;
    }
    void expect(const string& word) {
        if (!accept(word)) fail("expected "+word);
    }
    string name(bool declare=false) {
        if (current().kind!="ID") fail("expected identifier");
        string id = current().word;
        if (declare) {
            if (!scopes.back().insert(id).second) fail("duplicate declaration","Scope");
            symbols.push_back({id,scopes.size(),current().line});
        } else {
            auto it = scopes.rbegin();
            while (it!=scopes.rend() && !it->count(id)) ++it;
            if (it==scopes.rend()) fail("undeclared variable","Scope");
        }
        ++pos;
        return "v_"+id;
    }

    // Precedence climbing: a right operand accepts only tighter binary operators.
    string expr(int minimum=1) {
        static const unordered_map<string,int> level = {
            {"||",1},{"&&",2},{"==",3},{"!=",3},{"<",4},{">",4},{"<=",4},
            {">=",4},{"+",5},{"-",5},{"*",6},{"/",6},{"%",6}
        };
        string left;
        if (accept("(")) {
            left = expr();
            expect(")");
        } else if (current().word=="!" || current().word=="-") {
            string op = tokens[pos++].word;
            left = "("+op+expr(7)+")";
        } else if (current().kind=="NUM") left = tokens[pos++].word;
        else if (current().kind=="ID") left = name();
        else fail("expected expression");
        while (true) {
            auto it = level.find(current().word);
            if (it==level.end() || it->second<minimum) break;
            ++pos;
            string right = expr(it->second+1);
            left = "("+left+" "+it->first+" "+right+")";
        }
        return left;
    }
    string assignment() {
        string id = name();
        expect("=");
        return id+" = "+expr();
    }
    string condition() {
        expect("(");
        string value = expr();
        expect(")");
        return "("+value+")";
    }
    string block() {
        expect("shru");
        scopes.emplace_back();
        string code = "{\n";
        while (!accept("khtm")) {
            if (current().kind=="EOF") fail("expected khtm");
            istringstream lines(statement());
            string line;
            while (getline(lines,line)) code += "    "+line+"\n";
        }
        scopes.pop_back();
        return code+"}";
    }
    string statement() {
        string code;
        if (accept("int")) {
            code = "int "+name(true);
            if (accept("=")) code += " = "+expr();
        } else if (current().kind=="ID") code = assignment();
        else if (accept("agar")) {
            code = "if "+condition();
            code += " "+block();
            if (accept("wrna")) code += " else "+block();
            return code;
        } else if (accept("jabtak")) {
            code = "while "+condition();
            return code+" "+block();
        } else if (accept("for")) {
            expect("(");
            string init = assignment();
            expect(";");
            string test = expr();
            expect(";");
            string step = assignment();
            expect(")");
            return "for ("+init+"; "+test+"; "+step+") "+block();
        } else if (accept("do")) {
            code = "do "+block();
            expect("jabtak");
            code += " while "+condition();
        } else if (accept("input")) {
            expect("(");
            code = "if (!(std::cin >> "+name()+")) return 1";
            expect(")");
        } else if (accept("print")) {
            expect("(");
            code = "std::cout";
            do {
                if (current().kind=="STR") code += " << "+tokens[pos++].word;
                else code += " << ("+expr()+")";
            } while (accept(","));
            expect(")");
        } else if (accept("return")) code = "return "+expr();
        else fail("expected statement");
        expect(";");
        return code+";";
    }
public:
    explicit Parser(const vector<Token>& input) : tokens(input) {}
    Result program() {
        expect("int");
        expect("main");
        expect("(");
        expect(")");
        string body = block();
        if (current().kind!="EOF") fail("expected end of program");
        return {"#include <iostream>\nint main(void) "+body+"\n",symbols};
    }
};

Result parse(const vector<Token>& tokens) {
    return Parser(tokens).program();
}
