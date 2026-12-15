#!/bin/sh
# Build and run the modern C+ first-person block world.
#
# PLAY (default):  sh examples/raylib_demos/run_minecraft.sh
#   Opens a real raylib window and stays alive until Esc or window close.
#   WASD move, mouse look, left/right click to place/break blocks.
#
# PROOF (gate):    sh examples/raylib_demos/run_minecraft.sh proof
#                  sh examples/raylib_demos/run_minecraft.sh --proof
#   Runs the deterministic four-frame script twice against the real GPU
#   framebuffer and checks the 640x480 PNG, its checksum and repeatability.
#   Prints: MINECRAFT3D 12 12 0
set -u
D=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
cd "$D" || exit 2
ROOT=$(CDPATH= cd -- "$D/../.." && pwd)
# Resolve the C+ compiler while the caller's PATH is still intact.
C=$(printenv CPLUS_BIN || true)
if [ -z "$C" ]; then C="$ROOT/build/c+"; fi
export PATH=/usr/bin:/bin:/usr/sbin:/sbin:/opt/homebrew/bin
unset SDKROOT
OUT="$D/out"
SHOTS="$D/screenshots"
mkdir -p "$OUT" "$SHOTS"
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
BIN="$OUT/minecraft3d"
SRC="$D/minecraft3d.cp"
PNG="$SHOTS/minecraft3d.png"
FIRST="$OUT/minecraft3d.first.png"
COPY="$OUT/minecraft3d.png"
LOG="$OUT/minecraft3d.run.log"
LOG2="$OUT/minecraft3d.run2.log"

MODE=${1:-}
if [ "$MODE" = proof ] || [ "$MODE" = --proof ]; then
  PROOF=1
elif [ -n "$MODE" ]; then
  echo "usage: $0 [play|proof|--proof]" >&2
  exit 2
fi

build_game() {
  "$C" build "$SRC" --default --sanitize=none \
    -I"$D" -I"$RL/include" -o "$BIN" -- $LIBS \
    >"$OUT/minecraft3d.build.log" 2>&1
}

if [ -n "${PROOF:-}" ]; then
  pass=0; fail=0; cases=0
  check() { cases=$((cases+1)); if [ "$1" = ok ]; then pass=$((pass+1)); else fail=$((fail+1)); echo "MINECRAFT3D FAIL $2"; fi; }

  rm -f "$BIN" "$PNG" "$FIRST" "$COPY" "$LOG" "$LOG2"
  built=no
  if [ -n "$C" ] && [ -x "$C" ] && build_game; then
    check ok build; built=yes
  else
    check no build; tail -12 "$OUT/minecraft3d.build.log" 2>/dev/null
  fi

  # 1st deterministic proof run: real GPU first-person frame -> real PNG -> checksum.
  if [ "$built" = yes ]; then
    RAYLIB_PROOF=1 MINECRAFT3D_PNG="$PNG" timeout 30 "$BIN" >"$LOG" 2>&1 \
      && check ok run1 || { check no run1; tail -8 "$LOG" 2>/dev/null; }
  else check no run1; fi

  if [ -s "$PNG" ]; then check ok png; else check no png; fi
  MAGIC=$(head -c 8 "$PNG" 2>/dev/null | od -An -tx1 | tr -d " \n")
  [ "$MAGIC" = 89504e470d0a1a0a ] && check ok pngmagic || check no pngmagic
  IHDR=$(od -An -tx1 -j16 -N8 "$PNG" 2>/dev/null | tr -d " \n")
  [ "$IHDR" = 00000280000001e0 ] && check ok ihdr640x480 || check no ihdr640x480
  BYTES=$(wc -c < "$PNG" 2>/dev/null | tr -d " ")
  [ -n "$BYTES" ] && [ "$BYTES" -gt 1000 ] && check ok pngsize || check no pngsize

  grep -q 'MINECRAFT3D_PROOF ' "$LOG" 2>/dev/null && check ok proofline || check no proofline
  grep -q 'frames=4' "$LOG" 2>/dev/null && check ok frames || check no frames
  grep -Eq 'checksum=[0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f]' "$LOG" 2>/dev/null \
    && check ok checksum || check no checksum

  # 2nd run must produce byte-identical PNG (real determinism, not a canned file).
  cp "$PNG" "$FIRST" 2>/dev/null
  if [ "$built" = yes ]; then
    RAYLIB_PROOF=1 MINECRAFT3D_PNG="$PNG" timeout 30 "$BIN" >"$LOG2" 2>&1 \
      && check ok run2 || { check no run2; tail -8 "$LOG2" 2>/dev/null; }
  else check no run2; fi
  cmp -s "$FIRST" "$PNG" 2>/dev/null && check ok deterministic || check no deterministic

  grep -Eq 'blocks=[1-9][0-9]*' "$LOG" 2>/dev/null && check ok blocks || check no blocks

  echo "MINECRAFT3D $cases $pass $fail"
  exit "$fail"
fi

# --- PLAY: real interactive window until Esc / window close ----------------
if [ ! -x "$BIN" ] || [ "$SRC" -nt "$BIN" ]; then
  if [ -n "$C" ] && [ -x "$C" ] && build_game; then
    echo "MINECRAFT3D_PLAY built $BIN"
  else
    tail -12 "$OUT/minecraft3d.build.log" 2>/dev/null
    echo "MINECRAFT3D_PLAY build failed" >&2
    exit 1
  fi
fi
echo "MINECRAFT3D_PLAY launching $BIN (Esc or close the window to quit)"
exec "$BIN"
