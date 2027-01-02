#!/bin/sh
# Render art/cover.png from scratch. About a quarter of an hour on two cores.
#   pip install bpy numpy scipy pillow OpenEXR
#   art/cover/render.sh              the real thing, 2048x3072 scaled to 1024x1536
#   art/cover/render.sh 512 768 24   a quick draft, left in build/
set -eu
cd "$(dirname "$0")"
W=${1:-2048} H=${2:-3072} SAMPLES=${3:-72}
OUT=$(cd ../.. && pwd)/build/cover
mkdir -p "$OUT"
python3 ship.py "$W" "$H" "$SAMPLES" "$OUT/ship.exr" | grep '^mark' >"$OUT/marks"
mark() { sed -n "s/^mark $1 (\\([0-9.]*\\), \\([0-9.]*\\),.*/\\1 \\2/p" "$OUT/marks"; }
set -- $(mark spark) $(mark tip)
python3 sky.py "$OUT/ship.exr" "$OUT/clouds.npz" .5
python3 comp.py "$OUT/ship.exr" "$OUT/clouds.npz" "$OUT/picture.png" "$1" "$(python3 -c "print(1-$2)")"
python3 lettering.py "$OUT/picture.png" "$OUT/cover.png" "$3"
if [ "$W" = 2048 ]; then
    python3 -c "from PIL import Image; Image.open('$OUT/cover.png').resize((1024,1536),Image.LANCZOS).save('../cover.png',optimize=True)"
fi
echo "$OUT/cover.png"
