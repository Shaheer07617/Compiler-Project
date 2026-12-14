# Citu Phase 3 — Shaheer Baig, BSCS-23125

The compiler is written in C++17. From this folder on Linux run

    make
    ./citu --lex examples/sum.citu
    ./citu examples/sum.citu
    cat build/sum.symbols

Without Make, build with g++ -std=c++17 main.cpp lexer.cpp parser.cpp semantic.cpp -o citu

The first mode prints and saves token records. The default mode scans the original source and passes a vector of tokens to the parser in memory. On success it writes build/sum.tokens, build/sum.symbols and build/sum.cpp. An error exits with nonzero status and leaves previous outputs in place. Run generated code only after success.

    g++ -std=c++17 build/sum.cpp -o build/sum && ./build/sum

Expect Odd sum = 25. Try grade.citu with input 50 or count.citu without input.

## Source guide

- citu.hpp defines Token, Symbol and Result and the lex and parse interfaces.
- lexer.cpp scans complete words, integer literals, escaped strings, operators, comments and separators. It records one-based line numbers.
- parser.cpp uses recursive descent for statements and precedence climbing for expressions. The semantic analyzer tracks declarations and initialization. It emits C++ strings directly as specified in the design.
- main.cpp handles the command line, diagnostic files and errors.
- make test runs the Bash test harness with GNU timeout, including expected failures. The final line confirms success.

## Phase 3 — semantic analysis

Build with make and run ./citu examples/sum.citu. Use make test for the complete regression suite. The --lex mode still stops after tokenization.

The recursive-descent parser calls semantic.cpp through semantic.hpp during parsing. Each block owns a map from identifiers to unique declaration IDs. Lookup starts in the innermost scope. The symbol log keeps the original (name, depth, line) format. Semantic failures return exit status 1 and identify the source line. Old build outputs can remain after a failure.

The language has one variable type, int. Strings are allowed only as print items. An assignment checks its right side before marking the target initialized. Successful input also initializes its target. Variables must be initialized on every path reaching a read. A returning branch does not reach the next statement. Pre-test loops may run zero times. A do body runs at least once. For updates bind names in the header but check reads after the body.

The initialization rule is a Phase 3 extension to the original design. Analysis is conservative. It does not evaluate constant conditions or skip checks in short-circuited operands. It does not check overflow or division by zero.

Example rejected program

    int main() shru
        int x;
        print(x);
        return 0;
    khtm

The diagnostic points to line 3 and identifies the declaration on line 2. Change the declaration to int x = 0; to make the program valid.
