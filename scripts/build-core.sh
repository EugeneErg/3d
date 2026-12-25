#!/usr/bin/env bash
# Compiles the physics core to WebAssembly. Needs clang and lld.
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p build
"${CLANG:-clang++}" --target=wasm32 -std=c++20 -O3 -ffast-math -msimd128 -mbulk-memory \
  -nostdlib -fno-exceptions -fno-rtti -fvisibility=hidden \
  -Wl,--no-entry -Wl,--strip-all -Wl,--export-dynamic \
  -Icore/include core/src/bindings.cpp -o build/matter.wasm
