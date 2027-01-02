#!/bin/sh
set -eu
: "${WATCOM:?Set WATCOM to your OpenWatcom installation}"
export WATCOM
if [ -d "$WATCOM/binl64" ]; then
    export PATH="$WATCOM/binl64:$PATH"
else
    export PATH="$WATCOM/binl:$PATH"
fi
export INCLUDE="$WATCOM/h"
cd "$(dirname "$0")"
mkdir -p build bin
cp src/*.c src/*.H build/
(
    cd build
    # -zm gives each function its own segment, so the linker can drop the
    # ones a standalone Ghost Ship never calls.
    for f in room game ship deck pc; do
        wcc -q -bt=dos -0 -ms -os -s -zm -wx "$f.c"
    done
    wlink option quiet, eliminate, stack=4096, map=ghost.map \
        system com name GHOST.COM file room, game, ship, deck, pc
)
cp build/GHOST.COM bin/GHOST.COM
