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
echo 'All tests passed.'
