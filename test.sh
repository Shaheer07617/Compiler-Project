#!/bin/bash
set -eu
for file in examples/*.citu; do
    name=$(basename "$file" .citu)
    ./citu "$file"
    g++ -std=c++17 -Wall -Werror "build/$name.cpp" -o "build/$name"
done
check() {
    result=$(echo "$2" | timeout 3 "build/$1")
    [[ "$result" == "$3" ]] || { echo "unexpected $1 output: $result"; exit 1; }
}
check sum '' 'Odd sum = 25'
check count '' '3 2 1 0'
for pair in '-1 Invalid' '0 Fail' '49 Fail' '50 Pass' '100 Pass' '101 Invalid'; do
    check grade $pair
done
for bad in 'int x = @;' 'int x = 1' 'x = 4;' 'int a; int a;' 'print();' 'if (1) shru khtm' 'agar (1) shru khtm else shru khtm' 'while (0) shru khtm' 'agar (1) { }' 'agar (1) shuru khatam'; do
    echo "int main() shru $bad khtm" > build/error.citu
    if ./citu build/error.citu; then echo "Accepted $bad"; exit 1; fi
done
echo '8 output checks and 10 rejection checks passed.'
cat > build/keywords.citu <<'END'
int main() shru
    int i = 1;
    jabtak (i <= 2) shru
        agar (i == 1 && !(i != 1)) shru print(i, " "); khtm
        wrna shru print("100%"); khtm
        i = i + 1;
    khtm
    return 0;
khtm
END
./citu build/keywords.citu
g++ -std=c++17 -Wall -Werror build/keywords.cpp -o build/keywords
check keywords '' '1 100%'
echo 'Keyword and print check passed.'
./citu --lex examples/sum.citu > build/check.txt
cmp build/check.txt build/sum.tokens
test "$(wc -l <build/check.txt)" -eq 59
echo 'int main() shru int x = 10 - 3 - 2 * 4; agar (1) shru int x = 5; print(x); khtm print(x); return 0; khtm' >build/scope.citu
./citu build/scope.citu
g++ -std=c++17 build/scope.cpp -o build/scope
check scope '' '5-1'
grep -Fx "('x', 2, 1)" build/scope.symbols
for bad in 'int x = 01;' 'print("unfinished);' 'print(1,);' 'agar (1) shru int x; khtm print(x);' 'do shru khtm jabtak (0)' 'for (;;) shru khtm'; do
    echo "int main() shru $bad khtm" > build/error.citu
    if ./citu build/error.citu; then exit 1; fi
done

semantic_case() {
    printf 'int main() shru\n%s\nkhtm\n' "$2" >build/semantic.citu
    if [[ "$1" == ok ]]; then
        ./citu build/semantic.citu >/dev/null
    else
        if ./citu build/semantic.citu 2>build/diagnostic.txt; then
            echo "Unexpected acceptance: $2"; exit 1
        fi
        grep -q '^Semantic error on line 2:' build/diagnostic.txt
        grep -Fq "$1" build/diagnostic.txt
    fi
}
semantic_case 'already declared' 'int a; int a;'
semantic_case 'not declared' 'x = 1;'
semantic_case 'not declared' 'agar (1) shru int x = 1; khtm print(x);'
semantic_case 'before initialization' 'int x = x + 1;'
semantic_case 'before initialization' 'int x; x = x + 1;'
semantic_case 'before initialization' 'int x; int n; input(n); agar (n) shru x = 1; khtm print(x);'
semantic_case 'before initialization' 'int x; agar (1) shru int x = 1; khtm print(x);'
semantic_case 'before initialization' 'int x; jabtak (0) shru x = 1; khtm return x;'
semantic_case 'before initialization' 'int x; int i; for(i=0;i<2;i=i+1) shru x=1; khtm print(x);'
semantic_case 'before initialization' 'int x; int i; for(i=0;i<2;i=x) shru khtm'
semantic_case ok 'int x; input(x); print(x);'
semantic_case ok 'int x; int n; input(n); agar(n) shru x=1; khtm wrna shru x=2; khtm return x;'
semantic_case ok 'int x; int n; input(n); agar(n) shru return 0; khtm wrna shru x=2; khtm return x;'
semantic_case ok 'int x; do shru x=1; khtm jabtak(0); return x;'
semantic_case ok 'int x; int i; for(i=0;i<2;i=x) shru x=i+1; khtm return i;'
semantic_case ok 'int x; int i; int j; for(i=0;i<2;i=x) shru for(j=0;j<1;j=j+1) shru khtm x=i+1; khtm'
echo '16 semantic checks passed.'
printf 'int main() shru int x=2; print(x+3*4," ",(x+3)*4); return 0; khtm\n' >build/map.citu
./citu build/map.citu
g++ -std=c++17 -Wall -Werror build/map.cpp -o build/map
check map '' '14 20'
printf 'statement\tcitu_line\tcpp_line\tkind\n1\t1\t3\tint\n2\t1\t4\tprint\n3\t1\t5\treturn\n' | cmp - build/map.map.tsv
test "$(wc -l <build/sum.map.tsv)" -eq 8
echo 'Code generation and source mapping passed.'

# Compare Code Gen 1 and 2 on the same input, with g++ optimization disabled.
./citu --no-opt optimization.citu
./citu optimization.citu
cmp build/optimization.raw.map.tsv build/optimization.map.tsv
grep -Fq 'int v_base = 14;' build/optimization.cpp
grep -Fq 'int v_result = (v_x + v_base);' build/optimization.cpp
grep -Fq '(2 + (3 * 4))' build/optimization.raw.cpp
for name in optimization optimization.raw; do
    g++ -O0 -std=c++17 "build/$name.cpp" -o "build/$name"
    check "$name" 0 '14 -3 0'
    check "$name" 5 '19 -3 0'
    check "$name" -20 '-6 -3 0'
done
# These expressions must not be evaluated by the compiler. Inspect only.
echo 'int main() shru int x=1; print(2147483647+1, 1/0, 2%0, 0*(5/x), "2 + 3"); khtm' >build/guard.citu
./citu build/guard.citu
for text in '(2147483647 + 1)' '(1 / 0)' '(2 % 0)' '(0 * (5 / v_x))' '"2 + 3"'; do
    grep -Fq "$text" build/guard.cpp
done
echo 'Optimization checks passed.'

# Phase 5: compare generated programs with the host optimizer disabled.
cat >build/flow.citu <<'SRC'
int main() shru
    int x=9;
    input(x);
    int i=0;
    jabtak(i<3) shru
        x=x+1;
        i=i+1;
    khtm
    agar(x>0) shru int x=7; print(x," "); khtm
    wrna shru x=3; khtm
    print(x);
    return 0;
khtm
SRC
for source in phase5.citu examples/{grade,count,sum}.citu build/flow.citu; do
    stem=$(basename "$source" .citu)
    for mode in --no-opt --opt1 --opt2; do
        ./citu "$mode" "$source"
        suffix=${mode#--}
        if [[ $suffix == no-opt ]]; then suffix=raw; fi
        name="$stem.$suffix"
        g++ -std=c++17 -O0 "build/$name.cpp" -o "build/$name"
        case $stem in
            phase5) check "$name" 5 '12 5' ;;
            grade) check "$name" 50 Pass; check "$name" 101 Invalid; check "$name" 49 Fail ;;
            count) check "$name" '' '3 2 1 0' ;;
            sum) check "$name" '' 'Odd sum = 25' ;;
            flow) check "$name" 2 '7 5'; check "$name" -5 '3' ;;
        esac
    done
done
grep -Fq 'v_b = 12;' build/phase5.opt1.cpp
grep -Fq 'v_x = v_x;' build/phase5.opt1.cpp
if grep -Eq 'Unreachable|Skipped|v_x = v_x;|while' build/phase5.opt2.cpp; then exit 1; fi
cmp build/phase5.opt1.symbols build/phase5.opt2.symbols
test "$(wc -l <build/phase5.opt2.map.tsv)" -eq 7
echo 'int main() shru return 0; print(unknown); khtm' >build/bad5.citu
if ./citu --opt2 build/bad5.citu; then exit 1; fi
echo 'Phase 5 checks passed.'

# Phase 6: test separate compilation, independent linking and combined builds.
rm -f build/sum.opt1
./citu --object --opt1 examples/sum.citu
test -s build/sum.opt1.o
test ! -e build/sum.opt1
./citu --link build/sum.opt1.o
check sum.opt1 '' 'Odd sum = 25'
./citu --exe examples/grade.citu
check grade 49 Fail
check grade 50 Pass
check grade 101 Invalid
./citu --no-opt --exe examples/count.citu
check count.raw '' '3 2 1 0'
./citu --exe --opt2 phase5.citu
check phase5.opt2 5 '12 5'
cp examples/sum.citu 'build/space sample.citu'
./citu --exe 'build/space sample.citu'
check 'space sample' '' 'Odd sum = 25'
if ./citu --exe build/bad5.citu; then exit 1; fi
if ./citu --link build/nonexistent.o; then exit 1; fi
echo 'invalid object' >build/invalid.o
if ./citu --link build/invalid.o; then exit 1; fi
echo 'Phase 6 checks passed.'
