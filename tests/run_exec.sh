#!/bin/bash
# tests/run_exec.sh — Dual-backend test runner (TRD v2 §12.2)
# Compares compiled C execution (kagu run) vs interpreter (kagu run --interp) against .expected.out

set -u

KAGU="./build/kagu"
if [ ! -f "$KAGU" ] && [ ! -f "${KAGU}.exe" ]; then
    if command -v kagu >/dev/null 2>&1; then
        KAGU="kagu"
    fi
fi

TMP_DIR="${TMPDIR:-/tmp}"
[ -d "$TMP_DIR" ] || TMP_DIR="."
real_out="$TMP_DIR/kagu_exec_real_$$.txt"
interp_out="$TMP_DIR/kagu_exec_interp_$$.txt"

cleanup() {
    rm -f "$real_out" "$interp_out"
}
trap cleanup EXIT INT TERM

DIFF_CMD="diff -q"
if diff --strip-trailing-cr /dev/null /dev/null >/dev/null 2>&1; then
    DIFF_CMD="diff -q --strip-trailing-cr"
fi

pass=0
fail=0
total=0

for f in tests/cases/*.bnl; do
    [ -f "$f" ] || continue
    out="${f%.bnl}.expected.out"
    [ -f "$out" ] || continue

    total=$((total + 1))
    in="${f%.bnl}.in"
    [ -f "$in" ] || in=/dev/null

    case_failed=0

    # 1. Run compiled C execution backend
    $KAGU run "$f" < "$in" > "$real_out" 2>&1
    real_exit=$?
    if ! $DIFF_CMD "$real_out" "$out" >/dev/null 2>&1; then
        echo "FAIL (real):        $f"
        case_failed=1
    fi

    # 2. Run interpreter backend
    $KAGU run --interp "$f" < "$in" > "$interp_out" 2>&1
    interp_exit=$?
    if ! $DIFF_CMD "$interp_out" "$out" >/dev/null 2>&1; then
        echo "FAIL (interpreter): $f"
        case_failed=1
    fi

    if [ $real_exit -ne $interp_exit ]; then
        echo "FAIL (exit mismatch real=$real_exit interp=$interp_exit): $f"
        case_failed=1
    fi

    if [ $case_failed -eq 0 ]; then
        pass=$((pass + 1))
    else
        fail=$((fail + 1))
    fi
done

echo "passed $pass, failed $fail (total $total)"

if [ $fail -gt 0 ]; then
    exit 1
fi
exit 0
