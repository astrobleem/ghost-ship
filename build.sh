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
cp src/room.c src/game.c src/ship.c src/deck.c src/GAME.H src/PLANS.H build/
(
    cd build
    wcl -bt=dos -0 -mt -l=com -os -s -k4096 -fe=GHOST.COM -fm=ghost.map room.c game.c ship.c deck.c
)
cp build/GHOST.COM bin/GHOST.COM
