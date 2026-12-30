#!/bin/bash
# tests/run_tests.sh

# Grammar drift check
grep -q "okkhor" docs/grammar.ebnf || { echo "FAIL: okkhor missing from docs/grammar.ebnf"; exit 1; }

# T-164 regression: nao(okkhor) must emit scanf(" %c", ...) with a leading space.
# Without the space, a newline from a previous nao(shongkha) is consumed as the char.
./build/bnlangc tests/cases/164_char_input_mixed.bnl 2>/dev/null | grep -q '" %c"' \
    || { echo "FAIL: 164_char_input_mixed: generated C missing leading space before %c"; exit 1; }

# T-166 message coverage check: messages 46 through 52 must appear in tests/errors/*.expected.txt
msg_keys=(
    "er bhitore ekta okkhor dao"
    "er bhitore ekta okkhor-i rakha jabe"
    "okkhor er ses e ' nai"
    "chena jay na"
    "\"okkhor\"-e \"lekha\" rakha jabe na"
    "\"lekha\"-te \"okkhor\" rakha jabe na"
    "\"okkhor\" ar \"doshomik\" mesano jabe na"
)
for key in "${msg_keys[@]}"; do
    if ! grep -q "$key" tests/errors/*.expected.txt; then
        echo "FAIL: Missing test coverage for error message: $key"
        exit 1
    fi
done

DIFF_FLAGS=""
if diff --strip-trailing-cr /dev/null /dev/null > /dev/null 2>&1; then
    DIFF_FLAGS="--strip-trailing-cr"
fi

update=0
if [ "$1" = "--update" ]; then
    update=1
    echo "WARNING: Updating golden files!"
fi

pass=0
fail=0

# Positive cases
for f in tests/cases/*.bnl; do
    [ -e "$f" ] || continue
    exp="${f%.bnl}.expected.c"
    out="${f%.bnl}.actual.c"
    
    if [ $update -eq 1 ]; then
        ./build/bnlangc "$f" > "$exp" 2>/dev/null
    fi
    
    ./build/bnlangc "$f" > "$out" 2>/dev/null
    
    if diff -q $DIFF_FLAGS "$out" "$exp" > /dev/null 2>&1; then
        pass=$((pass+1))
    else
        echo "FAIL: $f"
        diff $DIFF_FLAGS "$exp" "$out"
        fail=$((fail+1))
    fi
    rm -f "$out"
done

# Error cases
for f in tests/errors/*.bnl; do
    [ -e "$f" ] || continue
    exp="${f%.bnl}.expected.txt"
    out="${f%.bnl}.actual.txt"
    
    if [ $update -eq 1 ]; then
        ./build/bnlangc "$f" > "$exp" 2>&1
    fi
    
    ./build/bnlangc "$f" > "$out" 2>&1
    if [ $? -eq 0 ] && grep -q "^#include" "$out" && grep -q "Line " "$exp"; then
        ./build/bnlangc --run "$f" < /dev/null > "$out" 2>&1
    fi
    
    if diff -q $DIFF_FLAGS "$out" "$exp" > /dev/null 2>&1; then
        pass=$((pass+1))
    else
        echo "FAIL: $f"
        diff $DIFF_FLAGS "$exp" "$out"
        fail=$((fail+1))
    fi
    rm -f "$out"
done

echo "passed $pass, failed $fail"

# Interpreter cases
ipass=0
ifail=0
for f in tests/cases/*.bnl; do
    [ -e "$f" ] || continue
    [ -f "${f%.bnl}.expected.out" ] || continue
    
    > /tmp/c_out.txt
    > /tmp/i_out.txt

    in="${f%.bnl}.in"
    [ -f "$in" ] || in=/dev/null

    ./build/kagu run "$f" < "$in" > /tmp/c_out.txt 2>&1
    ./build/kagu run --interp "$f" < "$in" > /tmp/i_out.txt 2>&1
    
    if diff -q $DIFF_FLAGS /tmp/c_out.txt /tmp/i_out.txt > /dev/null 2>&1; then
        ipass=$((ipass+1))
    else
        echo "INTERPRETER MISMATCH: $f"
        diff $DIFF_FLAGS /tmp/c_out.txt /tmp/i_out.txt
        ifail=$((ifail+1))
    fi
done

echo "interpreter passed $ipass, failed $ifail"

if [ $fail -gt 0 ] || [ $ifail -gt 0 ]; then
    exit 1
fi
exit 0


