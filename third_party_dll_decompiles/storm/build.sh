#!/bin/sh
# Build the reimplemented storm.dll (32-bit) for Lords of Magic Special Edition.
#
# Needs the llvm-mingw 32-bit C compiler (i686-w64-mingw32-clang).
# If it is not on PATH, point LLVM_MINGW_BIN at its bin folder, for example:
#   LLVM_MINGW_BIN=/opt/llvm-mingw/bin ./build.sh
#
# Z_SOLO keeps the bundled zlib inflate code from pulling in the gzip file
# helpers (gzguts.h), which are not included here.
#
# Output: build/storm.dll
set -eu
cd "$(dirname "$0")"

CC=i686-w64-mingw32-clang
if [ -n "${LLVM_MINGW_BIN:-}" ]; then
    CC="$LLVM_MINGW_BIN/$CC"
elif ! command -v "$CC" >/dev/null 2>&1 && [ -x /opt/llvm-mingw/bin/$CC ]; then
    CC=/opt/llvm-mingw/bin/$CC
fi

mkdir -p build
"$CC" -O2 -g -shared -DZ_SOLO -o build/storm.dll \
    src/storm.c src/stubs.s src/blast/blast.c \
    src/zlib/adler32.c src/zlib/crc32.c src/zlib/inffast.c \
    src/zlib/inflate.c src/zlib/inftrees.c src/zlib/zutil.c \
    src/storm.def

echo "Built build/storm.dll"
if command -v sha256sum >/dev/null 2>&1; then
    sha256sum build/storm.dll
fi
