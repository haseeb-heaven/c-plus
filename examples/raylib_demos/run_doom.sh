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

# Prefer a vendored raylib, otherwise the system/Homebrew install.
if [ -d "$ROOT/examples/raylib/lib" ]; then
  RL="$ROOT/examples/raylib"
elif command -v pkg-config >/dev/null 2>&1 && pkg-config --exists raylib; then
  RL=$(pkg-config --variable=prefix raylib)
else
  RL=$(brew --prefix raylib 2>/dev/null || echo /opt/homebrew/opt/raylib)
fi
RP=$(cd "$RL/lib" && pwd)
LIBS="-L$RL/lib -Wl,-rpath,$RP -lraylib -framework CoreVideo -framework IOKit -framework Cocoa -framework QuartzCore -framework GLUT -framework OpenGL -Wno-unused-command-line-argument"

OUT="$D/out"
mkdir -p "$OUT"
BIN="$OUT/doom3d"

[ -x "$C" ] || { echo "error: C+ compiler not found at $C" >&2; exit 1; }
"$C" build "$D/doom3d.cp" --default --sanitize=none \
  -I"$D" -I"$RL/include" -o "$BIN" -- $LIBS || exit 1

case "${1:-}" in
  proof|--proof) RAYLIB_PROOF=1 exec "$BIN" ;;
  *) exec "$BIN" ;;
esac
