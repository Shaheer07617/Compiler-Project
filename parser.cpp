#include "citu.hpp"
#include "codegen.hpp"
#include <stdexcept>
#include <unordered_map>
#include "semantic.hpp"
#include "optimizer1.hpp"
#include "optimizer2.hpp"
using namespace std;

class Parser {
    const vector<Token>& tokens;
    size_t pos = 0;
    SemanticAnalyzer sem;
    CodeGen gen;
    ConstantPropagation constants;
    bool propagate;
    DeadCode* dead;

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
            left = gen.unary(op,expr(7));
        } else if (current().kind=="NUM") left = tokens[pos++].word;
        else if (current().kind=="ID") {
            Token id = identifier();
            sem.read(id);
            left = gen.variable(id.word);
            if (propagate) left = constants.read(sem.resolve(id),left);
        }
        else fail("expected expression");
        while (true) {
            auto it = level.find(current().word);
            if (it==level.end() || it->second<minimum) break;
            ++pos;
            string right = expr(it->second+1);
            left = gen.binary(left,it->first,right);
        }
        return left;
    }
    string assignment(bool inHeader=false) {
        Token id = identifier();
        auto target = sem.resolve(id);
        expect("=");
        string value = expr();
        sem.write(target);
        if (propagate && !inHeader) constants.define(target,value);
        return gen.assign(id.word,value);
    }
    string condition() {
        expect("(");
        string value = expr();
        expect(")");
        return value;
    }
    void block(const string& kind,int at,const string& args="") {
        expect("shru");
        constants.boundary();
        sem.enter();
        gen.open(kind,at,args);
        while (!accept("khtm")) {
            if (current().kind=="EOF") fail("expected khtm");
            const auto first=pos;
            const bool reachable=sem.flow.reachable;
            statement(); // Always validate, even if the statement is unreachable.
            if (dead && !reachable) dead->discard(first,pos);
        }
        constants.boundary();
        sem.leave();
        if (kind!="do") gen.close();
    }
    void statement() {
        const auto start=pos;
        int at = current().line;
        if (accept("int")) {
            Token id = identifier();
            auto target = sem.declare(id);
            string value = gen.variable(id.word);
            if (accept("=")) {
                string rhs=expr();
                if (propagate) constants.define(target,rhs);
                value = gen.assign(id.word,rhs);
                sem.write(target);
            }
            gen.simple("int",at,value);
        } else if (current().kind=="ID") {
            gen.simple("assignment",at,assignment());
            // Only a standalone x = x; with a validated read may disappear.
            if (dead && pos==start+3 && tokens[start].word==tokens[start+2].word)
                dead->discard(start,pos+1);
        }
        else if (accept("agar")) {
            auto before = sem.flow;
            block("agar",at,condition());
            auto yes = sem.flow;
            sem.flow = before;
            if (accept("wrna")) block("wrna",tokens[pos-1].line);
            sem.merge(yes,sem.flow);
            return;
        } else if (accept("jabtak")) {
            auto before = sem.flow;
            constants.boundary();
            string test=condition();
            block("jabtak",at,test);
            if (dead && test=="0") dead->discard(start,pos);
            sem.flow = before;
            return;
        } else if (accept("for")) {
            expect("(");
            constants.boundary();
            string init = assignment(true);
            expect(";");
            string test = expr();
            expect(";");
            auto before = sem.flow;
            sem.startStep();
            string step = assignment(true);
            auto reads = sem.finishStep();
            expect(")");
            block("for",at,init+"; "+test+"; "+step);
            sem.checkStep(reads);
            sem.flow = before;
            return;
        } else if (accept("do")) {
            block("do",at);
            expect("jabtak");
            gen.close(condition());
        } else if (accept("input")) {
            expect("(");
            Token id = identifier();
            sem.write(sem.resolve(id));
            constants.forget(sem.resolve(id));
            expect(")");
            gen.simple("input",at,id.word);
        } else if (accept("print")) {
            expect("(");
            vector<string> items;
            do {
                if (current().kind=="STR") items.push_back(tokens[pos++].word);
                else items.push_back("("+expr()+")");
            } while (accept(","));
            expect(")");
            gen.print(at,items);
        } else if (accept("return")) {
            gen.simple("return",at,expr());
            sem.flow.reachable = false;
        } else fail("expected statement");
        expect(";");
    }
public:
    explicit Parser(const vector<Token>& input, int level, DeadCode* pass=nullptr)
        : tokens(input), gen(level), propagate(level>=2), dead(pass) {}
    Result program() {
        expect("int");
        expect("main");
        expect("(");
        expect(")");
        block("main",tokens.front().line);
        if (current().kind!="EOF") fail("expected end of program");
        return {gen.code(),sem.symbols,gen.mapping()};
    }
};

Result parse(const vector<Token>& tokens, int level) {
    if (level<3) return Parser(tokens,level).program();
    DeadCode pass(tokens.size());
    auto original=Parser(tokens,level,&pass).program();
    auto kept=pass.apply(tokens);
    auto result=Parser(kept,level).program();
    result.symbols=original.symbols;
    return result;
}
