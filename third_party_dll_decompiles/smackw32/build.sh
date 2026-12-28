#!/bin/sh
# Build the reimplemented smackw32.dll (32-bit) for Lords of Magic Special Edition.
#
# Needs the llvm-mingw 32-bit C compiler (i686-w64-mingw32-clang).
# If it is not on PATH, point LLVM_MINGW_BIN at its bin folder, for example:
#   LLVM_MINGW_BIN=/opt/llvm-mingw/bin ./build.sh
#
# Output: build/smackw32.dll
set -eu
cd "$(dirname "$0")"

CC=i686-w64-mingw32-clang
if [ -n "${LLVM_MINGW_BIN:-}" ]; then
    CC="$LLVM_MINGW_BIN/$CC"
elif ! command -v "$CC" >/dev/null 2>&1 && [ -x /opt/llvm-mingw/bin/$CC ]; then
    CC=/opt/llvm-mingw/bin/$CC
fi

mkdir -p build
"$CC" -O2 -g -shared -o build/smackw32.dll \
    src/smackw32.c src/smk_decode.c src/smk_audio.c src/smackw32.def \
    -lwinmm

echo "Built build/smackw32.dll"
if command -v sha256sum >/dev/null 2>&1; then
    sha256sum build/smackw32.dll
fi
