#!/bin/sh
# Host tests. Needs only gcc or clang: no DOS, no emulator.
set -eu
cd "$(dirname "$0")"
mkdir -p build
${CC:-cc} -g -O1 -fsanitize=address,undefined -Wall -Wno-misleading-indentation \
    -Isrc -o build/play tests/play.c src/game.c src/ship.c src/deck.c
build/play

${CC:-cc} -g -O1 -fsanitize=address,undefined -Wall -Wno-misleading-indentation \
    -Isrc -o build/saveio tests/saveio.c src/game.c src/ship.c
build/saveio
