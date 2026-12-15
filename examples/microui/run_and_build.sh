#!/bin/sh
# Usage: ./run.sh <yourfile.cp>
set -u

if [ $# -lt 1 ]; then
  echo "Usage: $0 <file.cp>" >&2
  exit 1
fi

TARGET="$1"

D=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
cd "$D" || exit 2
R=$(CDPATH= cd -- "$D/../.." && pwd)
C=${CPLUS_BIN:-"$R/build/c+"}
OUT="$D/out"
mkdir -p "$OUT"

# 1. Compile microui objects (skip if already present)
if [ ! -f "$OUT/microui.o" ]; then
  "$C" build "$R/stdlib/microui/microui.c" --legacy-c --sanitize=none \
    -std=c11 -I"$R" -I"$R/stdlib/microui" -I/opt/homebrew/include \
    -c -o "$OUT/microui.o" || exit 1
fi

if [ ! -f "$OUT/microui_backend.o" ]; then
  "$C" build "$R/stdlib/microui/microui_sdl3_backend.c" --legacy-c --sanitize=none \
    -std=c11 -I"$R" -I"$R/stdlib/microui" -I/opt/homebrew/include \
    -c -o "$OUT/microui_backend.o" || exit 1
fi

# 2. Build your file
BIN="$OUT/$(basename "$TARGET" .cp)"
"$C" build "$TARGET" --default --sanitize=none \
  -I"$R" -I"$R/stdlib/microui" \
  -o "$BIN" \
  -- "$OUT/microui.o" "$OUT/microui_backend.o" \
     -L/opt/homebrew/lib -Wl,-rpath,/opt/homebrew/lib \
     -lSDL3 -framework Cocoa -framework OpenGL -framework GLUT \
     -framework CoreVideo -framework IOKit -framework QuartzCore \
     -Wno-unused-command-line-argument || exit 1

# 3. Run it
exec "$BIN" "$@"
