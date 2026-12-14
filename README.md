# Citu Phase 2 — Shaheer Baig, BSCS-23125

The compiler is written in C++17. From this folder on Linux run

    make
    ./citu --lex examples/sum.citu
    ./citu examples/sum.citu
    cat build/sum.symbols

Without Make, build with g++ -std=c++17 main.cpp lexer.cpp parser.cpp -o citu

The first mode prints and saves token records. The default mode scans the original source and passes a vector of tokens to the parser in memory. On success it writes build/sum.tokens, build/sum.symbols and build/sum.cpp. An error exits with nonzero status and leaves previous outputs in place. Run generated code only after success.

    g++ -std=c++17 build/sum.cpp -o build/sum && ./build/sum

Expect Odd sum = 25. Try grade.citu with input 50 or count.citu without input.

## Source guide

- citu.hpp defines Token, Symbol and Result and the lex and parse interfaces.
- lexer.cpp scans complete words, integer literals, escaped strings, operators, comments and separators. It records one-based line numbers.
- parser.cpp uses recursive descent for statements and precedence climbing for expressions. A stack of sets tracks declarations. It emits C++ strings directly as specified in the design.
- main.cpp handles the command line, diagnostic files and errors.
- make test runs the Bash test harness with GNU timeout, including expected failures. The final line confirms success.
