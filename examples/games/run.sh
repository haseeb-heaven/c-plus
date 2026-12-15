#!/bin/sh
# Build and run the C+ 3D games in Modern C+ (Safe mode).
#
#   sh examples/games/run.sh minecraft
#   sh examples/games/run.sh doom
#   sh examples/games/run.sh littlewolf
#   sh examples/games/run.sh minecraft --proof   # extra args go to the game
set -u
DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
ROOT=$(CDPATH= cd -- "$DIR/../.." && pwd)
C=${CPLUS_BIN:-"$ROOT/build/c+"}
NAME=${1:-minecraft}
[ $# -gt 0 ] && shift
OUT="$DIR/out"
mkdir -p "$OUT"

case "$NAME" in
    minecraft)  SRC="$DIR/minecraft/minecraft.cp";   BIN=cplus_minecraft;  BACKEND=raylib ;;
    doom)       SRC="$DIR/doom/doom.cp";             BIN=cplus_doom;       BACKEND=raylib ;;
    littlewolf) SRC="$DIR/littlewolf/littlewolf.cp"; BIN=cplus_littlewolf; BACKEND=sdl2 ;;
    *) echo "usage: $0 [minecraft|doom|littlewolf]" >&2; exit 2 ;;
esac

[ -x "$C" ] || { echo "error: C+ compiler not found at $C" >&2; exit 1; }
[ -f "$SRC" ] || { echo "error: missing $SRC" >&2; exit 1; }

if [ "$BACKEND" = raylib ]; then
    . "$ROOT/examples/raylib_demos/raylib_env.sh"
    raylib_setup "$ROOT" "$OUT" || exit 2
    EXTRA_FLAGS="-I$RL/include"
    BUILD_LIBS="$RAYLIB_LIBS"
else
    command -v pkg-config >/dev/null 2>&1 || {
        echo "error: pkg-config is needed for SDL2" >&2
        exit 1
    }
    pkg-config --exists sdl2 || {
        echo "error: SDL2 not found (install sdl2)" >&2
        exit 1
    }
    # SDL's headers are system headers: -isystem keeps their own inline
    # helpers out of the C+ diagnostics.
    SDL_FLAGS=$(pkg-config --cflags sdl2 | sed 's/-I/-isystem/g')
    EXTRA_FLAGS="-std=c99 $SDL_FLAGS"
    BUILD_LIBS=$(pkg-config --libs sdl2)" -lm"
fi

echo "c+      $SRC -> $OUT/$BIN"
# shellcheck disable=SC2086  # deliberate word splitting of the flag strings
"$C" build "$SRC" --default --sanitize=none -I"$ROOT" $EXTRA_FLAGS \
    -o "$OUT/$BIN" -- $BUILD_LIBS || exit 1

cd "$OUT" || exit 2
exec "$OUT/$BIN" "$@"
