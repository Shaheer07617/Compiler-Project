#!/bin/bash
set -eu
temp=$(mktemp)
trap 'rm -f "$temp"' EXIT
for file in examples/*.citu; do
    ./citu --lex "$file" > "$temp"
    cmp "$temp" "build/$(basename "$file" .citu).tokens"
done
test "$(wc -l <build/sum.tokens)" -eq 59
echo 'int n = 07;' > build/bad.citu
if ./citu --lex build/bad.citu; then exit 1; fi
echo 'Lexer tests passed.'
