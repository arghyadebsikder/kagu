#!/bin/bash
set -e

mkdir -p build

OUTPUT=$(gcc -std=c11 -Wall -Wextra -g -Icompiler/include compiler/src/*.c compiler/api/*.c compiler/cli/main.c -o build/kagu 2>&1)
echo "$OUTPUT"
if echo "$OUTPUT" | grep -iq "warning"; then
    exit 1
fi
