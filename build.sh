#!/bin/sh
set -e

cd "$(dirname "$0")"

if [ ! -f rom/game.gbc ]; then
    echo "Missing rom/game.gbc" >&2
    exit 1
fi

if [ -z "$SAMEBOY_IN_DOCKER" ]; then
    docker build -t sameboy-wasm Web
    exec docker run --rm -u "$(id -u):$(id -g)" -e SAMEBOY_IN_DOCKER=1 -v "$PWD":/src -w /src sameboy-wasm ./build.sh
fi

FEATURES="-DGB_DISABLE_DEBUGGER -DGB_DISABLE_CHEATS -DGB_DISABLE_REWIND"
VERSION=$(cut -d' ' -f3 version.mk)

# TODO: Just patch the makefile instead of this monstrosity...
CORE=$(ls Core/*.c | grep -v -E '/(debugger|sm83_disassembler|symbol_hash|cheats|cheat_search|rewind)\.c$')

make build/bin/BootROMs/cgb_boot.bin PKG_CONFIG=true
mkdir -p build/web

emcc -O3 -std=gnu23 -I. $FEATURES \
    --embed-dir=build/bin/BootROMs --embed-dir=rom \
    -c Web/main.c -o build/web/main.o

emcc -O3 -ffast-math -std=gnu11 -D_GNU_SOURCE -I. -DGB_INTERNAL $FEATURES -DGB_VERSION="\"$VERSION\"" \
    $CORE build/web/main.o \
    -sALLOW_MEMORY_GROWTH -sSINGLE_FILE -sENVIRONMENT=web \
    -sEXPORTED_RUNTIME_METHODS=HEAPU8,HEAP16 \
    --shell-file Web/shell.html -o build/web/index.html

# Index.html should be enough?
rm -f build/sameboy-itch.zip
zip -q -j -X build/sameboy-itch.zip build/web/index.html

echo "Built build/web/index.html and build/sameboy-itch.zip"
