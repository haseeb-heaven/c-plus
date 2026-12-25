#!/bin/sh
# Regenerate the committed screenshot and gameplay GIF from a real engine run.
set -eu
DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
ROOT=$(CDPATH= cd -- "$DIR/../.." && pwd)
BIN="$ROOT/build/app/doom"
WAD=${DOOM_WAD:-"$DIR/doom1.wad"}
OUT="$ROOT/build/app/doom-proof"
mkdir -p "$OUT/frames" "$DIR/screenshots"
if [ ! -x "$BIN" ]; then sh "$ROOT/app/build.sh"; fi
[ -f "$WAD" ] || { echo "capture.sh: doom1.wad not found (set DOOM_WAD)" >&2; exit 3; }
rm -f "$OUT"/frames/*.ppm
DOOM_WAD="$WAD" "$BIN" --proof --steps 1000 --shot "$OUT/shot.ppm" \
    --record "$OUT/frames" --rec-start 700 --rec-end 900 > "$OUT/capture.log"
magick "$OUT/shot.ppm" -filter point -resize 200% "$DIR/screenshots/doom.png"
magick "$OUT/frames/f0045.ppm" -filter point -resize 200% "$DIR/screenshots/combat.png"
ffmpeg -y -loglevel error -framerate 17.5 -i "$OUT/frames/f%04d.ppm" \
    -vf "scale=640:400:flags=neighbor,split[s0][s1];[s0]palettegen=max_colors=128[p];[s1][p]paletteuse=dither=bayer" \
    -loop 0 "$DIR/screenshots/gameplay.gif"
echo "capture.sh: wrote $DIR/screenshots/doom.png, combat.png, gameplay.gif"
