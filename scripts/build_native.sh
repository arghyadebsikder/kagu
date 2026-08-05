#!/bin/bash
set -e

mkdir -p build

gcc -std=c11 -Wall -Wextra -g -Icompiler/include compiler/src/*.c compiler/api/*.c compiler/cli/main.c -o build/bnlangc
