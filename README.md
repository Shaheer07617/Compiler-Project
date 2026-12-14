# Citu compiler • Part 4, Phase 1
Shaheer Baig · BSCS-23125 · C++17

Build the combined project on Linux from the repository root.

    make
    ./citu --lex examples/sum.citu
    ./citu examples/sum.citu
    cat build/sum.cpp
    cat build/sum.map.tsv
    g++ -std=c++17 build/sum.cpp -o build/sum && ./build/sum
    make test

The sum output is Odd sum = 25. The grade example reads a score. The count example prints 3 2 1 0. The test harness uses Bash and GNU timeout. Expected rejection messages are part of the tests.

## One-to-one statement translation

This implementation interprets 1-1 as direct translation from each Citu statement to a C++ statement or control header. It does not count physical lines, machine instructions or tokens. No optimization or three-address-code pass is used.

lexer.cpp scans the input. parser.cpp recognizes the grammar and calls semantic.cpp for scope and initialization checks. During parsing, codegen.cpp emits into memory. main.cpp writes the token list, symbol log, C++ translation unit and mapping only after successful full analysis. The --lex mode writes only tokens. Old files can remain after errors.

| Citu | C++17 |
|---|---|
| int x = 4; | int v_x = 4; |
| x = x + 1; | v_x = (v_x + 1); |
| input(x); | if (!(std::cin >> v_x)) return 1; |
| print(x); | std::cout << (v_x); |
| agar / wrna | if / else |
| jabtak | while |
| do ... jabtak | do ... while |
| for | for |
| return | return |

The tab-separated .map.tsv file contains statement index, first Citu line, first C++ line and statement kind. All numbers start at 1. An agar with wrna is one compound statement. Nested statements get their own entries. A for header is one statement, including its initializer and update. A do loop maps to its opening line. The entry function, braces and include directive are structural and excluded. Multiple source statements may share a line.

The language uses int variables and print-only strings. The analyzer conservatively checks initialization without constant path evaluation. Division by zero and overflow remain unchecked.
