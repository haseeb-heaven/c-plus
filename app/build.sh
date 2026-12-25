#!/bin/sh
# Build all six C+ CLI ports into build/app (override with CLI_BIN_DIR).
set -eu
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
CPLUS=${CPLUS_BIN:-"$ROOT/build/c+"}
OUT=${CLI_BIN_DIR:-"$ROOT/build/app"}
if [ ! -x "$CPLUS" ]; then
    echo "build.sh: C+ compiler not found at $CPLUS (build it first: cmake --build build --target c+ --parallel 2)" >&2
    exit 1
fi
mkdir -p "$OUT"
FLAGS="--release --default --no-werror --sanitize=none"
# shellcheck disable=SC2086
nice -n 10 "$CPLUS" "$ROOT/app/cawk/cawk.cp" $FLAGS -I"$ROOT" -l m -o "$OUT/cawk-rel"
# shellcheck disable=SC2086
nice -n 10 "$CPLUS" "$ROOT/app/cjq/cjq.cp" $FLAGS -I"$ROOT" -l m -o "$OUT/cjq-rel"
# shellcheck disable=SC2086
nice -n 10 "$CPLUS" "$ROOT/app/ctools/ctools.cp" $FLAGS \
    -I"$ROOT" -I"$ROOT/app/ctools" -o "$OUT/ctools-rel"
for tool in cgrep cfd cdu; do
    # shellcheck disable=SC2086
    nice -n 10 "$CPLUS" "$ROOT/app/$tool/$tool.cp" $FLAGS -I"$ROOT" -o "$OUT/$tool"
done
SDL_CFLAGS=""
SDL_LIBS=""
if command -v pkg-config >/dev/null 2>&1 && pkg-config --exists sdl3; then
    SDL_CFLAGS=$(pkg-config --cflags sdl3)
    SDL_LIBS=$(pkg-config --libs sdl3)
fi
if [ -n "$SDL_LIBS" ]; then
    # shellcheck disable=SC2086
    nice -n 10 "$CPLUS" "$ROOT/app/doom/doom.cp" "$ROOT/app/doom/doom_engine.cp" $FLAGS \
        -I"$ROOT/app/doom" $SDL_CFLAGS -o "$OUT/doom" $SDL_LIBS -lm
    DOOM_OUT="$OUT/doom"
else
    echo "build.sh: SDL3 not found; skipping app/doom (install SDL3 to build the game)" >&2
    DOOM_OUT=""
fi
echo "CLI_TOOLS built $OUT/{cawk-rel,cjq-rel,ctools-rel,cgrep,cfd,cdu}${DOOM_OUT:+ $DOOM_OUT}"

# --- cedit: Markdown editor (SDL3) -----------------------------------------
if pkg-config --exists sdl3 2>/dev/null; then
    # shellcheck disable=SC2086
    nice -n 10 "$CPLUS" "$ROOT/app/cedit/cedit.cp" $FLAGS \
        -I"$ROOT" $(pkg-config --cflags sdl3) -o "$OUT/cedit" -- \
        $(pkg-config --libs sdl3) -Wno-unused-command-line-argument
    echo "CEDIT built $OUT/cedit"
else
    echo "build.sh: skipping cedit (SDL3 development files missing)" >&2
fi
