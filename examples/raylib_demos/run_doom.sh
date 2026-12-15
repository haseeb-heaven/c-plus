#!/bin/sh
# Build and run the modern C+ 3D raycast FPS (examples/raylib_demos/doom3d.cp).
#
# PLAY (default):  sh examples/raylib_demos/run_doom.sh
#   Opens a real raylib window; WASD/mouse, Esc quits.
#
# PROOF (gate):    sh examples/raylib_demos/run_doom.sh proof
#   Runs the deterministic five-frame script and prints DOOM3D_PROOF.
set -u
D=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
cd "$D" || exit 2
ROOT=$(CDPATH= cd -- "$D/../.." && pwd)
C=${CPLUS_BIN:-"$ROOT/build/c+"}
export PATH=/usr/bin:/bin:/usr/sbin:/sbin:/opt/homebrew/bin
unset SDKROOT

OUT="$D/out"
mkdir -p "$OUT"

. "$D/raylib_env.sh"
raylib_setup "$ROOT" "$OUT" || exit 2
LIBS="$RAYLIB_LIBS"
BIN="$OUT/doom3d"

[ -x "$C" ] || { echo "error: C+ compiler not found at $C" >&2; exit 1; }
"$C" build "$D/doom3d.cp" --default --sanitize=none \
  -I"$D" -I"$RL/include" -o "$BIN" -- $LIBS || exit 1

case "${1:-}" in
  proof|--proof) RAYLIB_PROOF=1 exec "$BIN" ;;
  *) exec "$BIN" ;;
esac
