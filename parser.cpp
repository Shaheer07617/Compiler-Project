#include "citu.hpp"
#include <sstream>
#include <stdexcept>
#include <unordered_map>
#include "semantic.hpp"
using namespace std;

class Parser {
    const vector<Token>& tokens;
    size_t pos = 0;
    SemanticAnalyzer sem;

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
    Token identifier() {
        if (current().kind!="ID") fail("expected identifier");
        return tokens[pos++];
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
        else if (current().kind=="ID") {
            Token id = identifier();
            sem.read(id);
            left = "v_"+id.word;
        }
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
        Token id = identifier();
        auto target = sem.resolve(id);
        expect("=");
        string value = expr();
        sem.write(target);
        return "v_"+id.word+" = "+value;
    }
    string condition() {
        expect("(");
        string value = expr();
        expect(")");
        return "("+value+")";
    }
    string block() {
        expect("shru");
        sem.enter();
        string code = "{\n";
        while (!accept("khtm")) {
            if (current().kind=="EOF") fail("expected khtm");
            istringstream lines(statement());
            string line;
            while (getline(lines,line)) code += "    "+line+"\n";
        }
        sem.leave();
        return code+"}";
    }
    string statement() {
        string code;
        if (accept("int")) {
            Token id = identifier();
            auto target = sem.declare(id);
            code = "int v_"+id.word;
            if (accept("=")) {
                code += " = "+expr();
                sem.write(target);
            }
        } else if (current().kind=="ID") code = assignment();
        else if (accept("agar")) {
            code = "if "+condition();
            auto before = sem.flow;
            code += " "+block();
            auto yes = sem.flow;
            sem.flow = before;
            if (accept("wrna")) code += " else "+block();
            sem.merge(yes,sem.flow);
            return code;
        } else if (accept("jabtak")) {
            code = "while "+condition();
            auto before = sem.flow;
            code += " "+block();
            sem.flow = before; // A pre-test loop can execute zero times.
            return code;
        } else if (accept("for")) {
            expect("(");
            string init = assignment();
            expect(";");
            string test = expr();
            expect(";");
            auto before = sem.flow;
            sem.startStep();
            string step = assignment();
            auto reads = sem.finishStep();
            expect(")");
            code = "for ("+init+"; "+test+"; "+step+") "+block();
            sem.checkStep(reads);
            sem.flow = before;
            return code;
        } else if (accept("do")) {
            code = "do "+block();
            expect("jabtak");
            code += " while "+condition();
        } else if (accept("input")) {
            expect("(");
            Token id = identifier();
            sem.write(sem.resolve(id));
            code = "if (!(std::cin >> v_"+id.word+")) return 1";
            expect(")");
        } else if (accept("print")) {
            expect("(");
            code = "std::cout";
            do {
                if (current().kind=="STR") code += " << "+tokens[pos++].word;
                else code += " << ("+expr()+")";
            } while (accept(","));
            expect(")");
        } else if (accept("return")) {
            code = "return "+expr();
            sem.flow.reachable = false;
        }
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
        return {"#include <iostream>\nint main(void) "+body+"\n",sem.symbols};
    }
};

Result parse(const vector<Token>& tokens) {
    return Parser(tokens).program();
}
