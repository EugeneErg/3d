#!/bin/sh
# Собирает переводчик Safari (WebKit, WGSL → Metal) и проверяет им программу видеокарты: что в ней запрещено и во что она превращается.
# scripts/apple/translator.sh папка        – скачать и собрать, около 10 минут; нужны clang, cmake, ninja, ruby, ICU
# папка/b/bin/wgslc --dump-generated-code программа.wgsl точка_входа
# Ловит ошибки текста. Не ловит потерю видеокарты: Apple ограничивает число потоков в группе памятью программы, а Safari этого не проверяет.
set -e
git clone -q --depth 1 --filter=blob:none --sparse https://github.com/WebKit/WebKit.git "$1"; cd "$1"
git sparse-checkout set Source/WebGPU/WGSL Source/WTF Source/bmalloc Source/cmake Source/ThirdParty/capstone Source/ThirdParty/unifdef Tools/Scripts
cat > Source/CMakeLists.txt <<'C'
add_subdirectory(bmalloc)
add_subdirectory(WTF)
add_library(jscstub INTERFACE)
target_link_libraries(jscstub INTERFACE WebKit::WTF)
add_library(WebKit::JavaScriptCore ALIAS jscstub)
add_subdirectory(WebGPU/WGSL)
C
: > Tools/CMakeLists.txt
sed -i 's/^\(#define IGNORE_CLANG_STATIC_ANALYZER_WARNINGS_ATTRIBUTE(warning, ...)\) \[\[clang::suppress\]\]/\1/' Source/WTF/wtf/Compiler.h  # clang 18 не принимает
cmake -S . -B b -G Ninja -DPORT=JSCOnly -DCMAKE_BUILD_TYPE=Release -DENABLE_STATIC_JSC=ON -DENABLE_API_TESTS=OFF -DUSE_SYSTEM_MALLOC=ON -DUSE_CAPSTONE=OFF -DDEVELOPER_MODE=OFF -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++
ninja -C b wgslc
