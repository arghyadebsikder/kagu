#!/bin/bash
set -e

if ! command -v emcc &> /dev/null
then
    echo "emcc could not be found. Please install Emscripten and add it to your PATH."
    exit 1
fi

mkdir -p build

emcc compiler/src/*.c compiler/api/*.c \
  -Icompiler/include \
  -o build/bnlang.js \
  -O2 \
  -s WASM=0 \
  -s DYNAMIC_EXECUTION=0 \
  -s MODULARIZE=1 \
  -s EXPORT_NAME=createBNLang \
  -s EXPORTED_FUNCTIONS='["_bnlang_compile","_bnlang_compile_with_input","_bnlang_free","_malloc","_free"]' \
  -s EXPORTED_RUNTIME_METHODS='["cwrap","UTF8ToString","stringToUTF8","lengthBytesUTF8"]' \
  -s ALLOW_MEMORY_GROWTH=1 \
  -s ENVIRONMENT=web
