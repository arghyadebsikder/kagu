#!/bin/bash
# Compile hello.c to hello.js using emcc
emcc hello.c \
  -o hello.js \
  -O2 \
  -s WASM=0 \
  -s DYNAMIC_EXECUTION=0 \
  -s MODULARIZE=1 \
  -s EXPORT_NAME=createSpikeModule \
  -s EXPORTED_FUNCTIONS='["_spike_echo","_spike_free","_malloc","_free"]' \
  -s EXPORTED_RUNTIME_METHODS='["cwrap","ccall","UTF8ToString","stringToUTF8","lengthBytesUTF8"]' \
  -s ALLOW_MEMORY_GROWTH=1

# Copy to React Native app
cp hello.js RNTest/
