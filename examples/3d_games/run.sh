#!/bin/sh
# Build and run the C+ 3D games.
#
#   sh examples/3d_games/run.sh minecraft   # default
#   sh examples/3d_games/run.sh doom
#
# Uses the bundled raylib when the system has none (see raylib_env.sh).
set -u
D=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
ROOT=$(CDPATH= cd -- "$D/../.." && pwd)
cd "$D" || exit 2
C=${CPLUS_BIN:-"$ROOT/build/c+"}
OUT="$D/out"
mkdir -p "$OUT"

. "$ROOT/examples/raylib_demos/raylib_env.sh"
raylib_setup "$ROOT" "$OUT" || exit 2

case "${1:-minecraft}" in
    minecraft) SRC=mini_minecraft.cp; BIN=mini_minecraft ;;
    doom)      SRC=mini_doom.cp;      BIN=mini_doom ;;
    *)         echo "usage: $0 [minecraft|doom]" >&2; exit 2 ;;
esac

[ -x "$C" ] || { echo "error: C+ compiler not found at $C" >&2; exit 1; }
"$C" build "$SRC" --default --no-werror --sanitize=none \
    -I"$ROOT" -I"$RL/include" -o "$OUT/$BIN" -- $RAYLIB_LIBS || exit 1
exec "$OUT/$BIN"
