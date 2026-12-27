#!/usr/bin/env bash
# Compiles the physics core to WebAssembly. Needs clang and lld.
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p build
build() {
  "${CLANG:-clang++}" --target=wasm32 -std=c++20 -O3 -ffast-math -fno-finite-math-only -msimd128 -mbulk-memory \
    -nostdlib -fno-exceptions -fno-rtti -fno-threadsafe-statics -fvisibility=hidden \
    -Wl,--no-entry -Wl,--strip-all -Wl,--export-dynamic -Wl,-z,stack-size=262144 \
    -Icore/include "core/src/$1.cpp" -o "build/$2.wasm"
}
build stiff_bindings stiff
build flow_bindings flow
