# Citu compiler • Phase 6 — Executable generation and linking

## Build and run on Linux Mint

Requires GNU Make and g++ with C++17 support. From the project root run

    make
    ./citu --exe examples/sum.citu && ./build/sum

Expected output is Odd sum = 25. Use && so an earlier executable cannot run when this compilation fails.

To demonstrate the two stages separately run

    ./citu --object examples/grade.citu
    ./citu --link build/grade.o
    echo 50 | ./build/grade

Expected output is Pass. To build with constant propagation and dead code elimination run

    ./citu --opt2 --exe phase5.citu && echo 5 | ./build/phase5.opt2

Expected output is 12 5. The flags --no-opt, --opt1 and --opt2 select the existing Citu optimization levels and produce .raw, .opt1 and .opt2 filename suffixes. No stage flag keeps Phase 4/5 source-only behavior.

### What the linker does

The Citu front end checks the source and generates C++17. linker.cpp starts g++ with -c to compile the generated translation unit into a relocatable object. A second g++ invocation supplies the platform startup code, C++ runtime and system linker. The result is a native Linux executable without an .exe extension. This is a compiler driver that delegates object generation and linking to the host toolchain. It handles one object containing a single main. It does not implement ELF relocation or multi-module Citu compilation.

The --link command accepts a trusted build/NAME.o path and writes build/NAME. Only link objects you trust. The build directory is for generated files. Reusing a source stem replaces outputs. Failed builds may leave older files present. The compiler never runs a generated executable automatically.

Run make test for regression and linkage checks. Deliberately malformed programs and missing or invalid object tests print expected errors. Look for Phase 6 checks passed at the end.

## Previous phases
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

This implementation interprets 1-1 as direct translation from each Citu statement to a C++ statement or control header. It does not count physical lines, machine instructions or tokens. Local expression optimization preserves the statement mapping.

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

## Code Gen 2 — slightly optimized

The default generator simplifies expressions while the parser builds them. The --no-opt option selects the previous direct translation. Both modes use identical lexical, syntax and semantic checks. No extra optimization flags are required in g++.

    make
    ./citu --no-opt optimization.citu
    ./citu optimization.citu
    diff -u build/optimization.raw.cpp build/optimization.cpp
    g++ -std=c++17 -O0 build/optimization.cpp -o build/demo
    echo 5 | ./build/demo

Expect 19 -3 0. Differences from diff are intentional. Baseline filenames use .raw before the extension. The sample is in the repository root to simplify GitHub upload.

- Constant folding evaluates literal arithmetic, comparisons, logical operations and unary expressions. Precedence makes 2 + 3 * 4 become 14.
- Algebraic simplification removes neutral operations. For example, (x + 0) * 1 becomes x.
- Short-circuit simplification replaces 0 && expression with 0 and a nonzero literal || expression with 1. The right operand is still parsed and checked.
- The generator leaves unsafe folds such as 1 / 0, 2 % 0 and out-of-range arithmetic in the output. This does not make them safe to execute. It preserves expressions such as 0 * (5 / x) because discarding the right operand would remove a potentially failing operation.

The default Phase 4 mode does not propagate variable values across statements or change control flow. Run make test to compare the two modes, verify the statement maps and rerun the earlier compiler tests.

## Phase 5 — Optimizers 1 and 2

Use the following commands from the repository root.

    make
    ./citu --no-opt phase5.citu
    ./citu phase5.citu
    ./citu --opt1 phase5.citu
    ./citu --opt2 phase5.citu
    diff -u build/phase5.opt1.cpp build/phase5.opt2.cpp
    g++ -std=c++17 -O0 build/phase5.opt2.cpp -o build/demo5
    echo 5 | ./build/demo5
    make test

The expected output is 12 5. Differences shown by diff are intentional.

| Option | Output | Optimization |
|---|---|---|
| --no-opt | phase5.raw.cpp | Direct C++ generation |
| No option | phase5.cpp | Code Gen 2 expression simplification |
| --opt1 | phase5.opt1.cpp | Code Gen 2 plus local constant propagation |
| --opt2 | phase5.opt2.cpp | Optimizer 1 plus dead code removal |

Optimizer 1 (optimizer1.hpp) tracks known integer values by declaration ID during parsing. For int a = 4 followed by int b = a * 3, the generated initializer for b becomes 12. Input and unknown writes invalidate the target. Block boundaries and loop headers conservatively clear facts. No cross-iteration inference is attempted.

Optimizer 2 (optimizer2.hpp) marks complete token ranges for removal during a validated parse. It handles standalone x = x, jabtak with a condition folded to zero, and statements unreachable after returns. It keeps input and other observable operations on reachable paths. It does not attempt general unused-variable removal. The second parse rebuilds C++ and the line map. Tokens and declaration logs still describe the original source.

The two passes are integrated with parser.cpp. Both preserve the original integer-only grammar. The generated maybe_unused attribute suppresses warnings when substitutions remove the last use of a declaration. The optimizer makes no guarantee of faster machine code.
