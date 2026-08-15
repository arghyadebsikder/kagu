#!/bin/bash
# tests/run_tests.sh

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
    
    if diff -q --strip-trailing-cr "$out" "$exp" > /dev/null 2>&1; then
        pass=$((pass+1))
    else
        echo "FAIL: $f"
        diff --strip-trailing-cr "$exp" "$out"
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
    
    if diff -q --strip-trailing-cr "$out" "$exp" > /dev/null 2>&1; then
        pass=$((pass+1))
    else
        echo "FAIL: $f"
        diff --strip-trailing-cr "$exp" "$out"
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
    
    > /tmp/c_out.txt
    > /tmp/i_out.txt

    ./build/bnlangc "$f" > /tmp/o.c 2>/dev/null
    if gcc /tmp/o.c -o /tmp/p.exe 2>/dev/null; then
        /tmp/p.exe > /tmp/c_out.txt
    else
        cat /tmp/o.c > /tmp/c_out.txt
    fi
    
    ./build/bnlangc --run "$f" > /tmp/i_out.txt 2>/dev/null
    
    if diff -q --strip-trailing-cr /tmp/c_out.txt /tmp/i_out.txt > /dev/null 2>&1; then
        ipass=$((ipass+1))
    else
        echo "INTERPRETER MISMATCH: $f"
        diff --strip-trailing-cr /tmp/c_out.txt /tmp/i_out.txt
        ifail=$((ifail+1))
    fi
done

echo "interpreter passed $ipass, failed $ifail"

if [ $fail -gt 0 ] || [ $ifail -gt 0 ]; then
    exit 1
fi
exit 0

