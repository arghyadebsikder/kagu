#!/bin/bash
set -e

mkdir -p build

set +e
OUTPUT=$(gcc -std=c11 -Wall -Wextra -g -Icompiler/include compiler/src/*.c compiler/api/*.c compiler/cli/*.c -o build/kagu 2>&1)
STATUS=$?
set -e
if [ -n "$OUTPUT" ]; then
    echo "$OUTPUT"
fi
if [ $STATUS -ne 0 ] || echo "$OUTPUT" | grep -iq "warning"; then
    exit 1
fi

cp build/kagu build/bnlangc 2>/dev/null || cp build/kagu.exe build/bnlangc.exe 2>/dev/null || true

gcc -std=c11 -Wall -Wextra -g -Icompiler/include compiler/src/keywords.c tests/unit/test_keywords.c -o build/test_keywords
gcc -std=c11 -Wall -Wextra -g -Icompiler/include compiler/src/*.c tests/unit/test_char_lexer.c -o build/test_char_lexer
gcc -std=c11 -Wall -Wextra -g -Icompiler/include compiler/src/*.c tests/unit/test_ghor.c -o build/test_ghor
gcc -std=c11 -Wall -Wextra -g -Icompiler/include compiler/cli/cc_detect.c tests/unit/test_cc_detect.c -o build/test_cc_detect


