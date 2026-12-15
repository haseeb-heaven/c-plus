#!/bin/sh
# Build and run the modern C+ raycasting FPS (E1M1).
#
# PLAY (default):  sh examples/raylib_demos/run_doom_pico.sh
#   Builds with c+ only and execs a real windowed E1M1 raycasting FPS.
#   WASD move, turn/fire; stays open until Esc or the window is closed.
#
# PROOF (gate):    sh examples/raylib_demos/run_doom_pico.sh proof
#                  sh examples/raylib_demos/run_doom_pico.sh --proof
#   Runs the deterministic five-frame script twice and checks the real
#   640x480 PNG, its CRC-32 and byte-for-byte repeatability.
#   Prints: DOOM_PICO_CPLUS 12 12 0
set -u
D=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
cd "$D" || exit 2
ROOT=$(CDPATH= cd -- "$D/../.." && pwd)
# Resolve the C+ compiler while the caller's PATH is still intact.
C=$(printenv CPLUS_BIN 2>/dev/null)
[ -n "$C" ] || C="$ROOT/build/c+"
if [ ! -x "$C" ]; then C=$(command -v c+ 2>/dev/null || true); fi
export PATH=/usr/bin:/bin:/usr/sbin:/sbin:/opt/homebrew/bin
unset SDKROOT
SRC="$ROOT/examples/doom_pico_cplus"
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
RP=$(cd "$RL/lib" 2>/dev/null && pwd || true)
LIBS="-L$RP -Wl,-rpath,$RP -lraylib -framework CoreVideo -framework IOKit -framework Cocoa -framework QuartzCore -framework GLUT -framework OpenGL -Wno-unused-command-line-argument"
BIN="$OUT/doom_pico_plus"
PNG="$SHOTS/doom_pico_plus.png"
FIRST="$OUT/doom_pico_plus.first.png"
LOG="$OUT/doom_pico_plus.run.log"
LOG2="$OUT/doom_pico_plus.run2.log"

MODE=${1:-}
case "$MODE" in
  ''|play) ;;
  proof|--proof) PROOF_GATE=1 ;;
  *) echo "usage: $0 [play|proof]" >&2; exit 2 ;;
esac

build_doom() {
  "$C" build "$SRC/fps_main.cp" --default --sanitize=none \
    -I"$ROOT" -I"$SRC" -I"$RL/include" -o "$BIN" -- $LIBS \
    >"$OUT/doom_pico_plus.build.log" 2>&1
}

if [ -n "${PROOF_GATE:-}" ]; then
  pass=0; fail=0; cases=0
  check() { cases=$((cases+1)); if [ "$1" = ok ]; then pass=$((pass+1)); else fail=$((fail+1)); echo "DOOM_PICO_CPLUS FAIL $2"; fi; }

  rm -f "$BIN" "$PNG" "$FIRST" "$LOG" "$LOG2"
  built=no
  if [ -x "$C" ] && build_doom; then
    check ok build; built=yes
  else
    check no build; tail -12 "$OUT/doom_pico_plus.build.log" 2>/dev/null
  fi

  if [ "$built" = yes ]; then
    RAYLIB_PROOF=1 DOOM_PICO_PNG="$PNG" timeout 40 "$BIN" >"$LOG" 2>&1 && check ok run1 || { check no run1; tail -10 "$LOG" 2>/dev/null; }
  else check no run1; fi

  if [ -s "$PNG" ]; then check ok png; else check no png; fi
  MAGIC=$(head -c 8 "$PNG" 2>/dev/null | od -An -tx1 | tr -d '[:space:]')
  [ "$MAGIC" = 89504e470d0a1a0a ] && check ok pngmagic || check no pngmagic
  IHDR=$(od -An -tx1 -j16 -N8 "$PNG" 2>/dev/null | tr -d '[:space:]')
  [ "$IHDR" = 00000280000001e0 ] && check ok ihdr640x480 || check no ihdr640x480
  BYTES=0
  [ -s "$PNG" ] && BYTES=$(wc -c < "$PNG" | tr -d '[:space:]')
  [ "$BYTES" -gt 2000 ] && check ok pngsize || check no pngsize

  grep -q 'DOOM_PICO_PROOF ' "$LOG" 2>/dev/null && check ok proofline || check no proofline
  grep -Eq 'crc32=[0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f]' "$LOG" 2>/dev/null && check ok crcfield || check no crcfield
  grep -Eq 'kills=[1-9]' "$LOG" 2>/dev/null && check ok kills || check no kills

  if [ -s "$PNG" ]; then
    ACTUAL=$(python3 -c 'import zlib,sys; print("%08x" % zlib.crc32(open(sys.argv[1],"rb").read()))' "$PNG" 2>/dev/null)
    grep -q "crc32=$ACTUAL" "$LOG" 2>/dev/null && check ok crcverified || check no crcverified
  else check no crcverified; fi

  cp "$PNG" "$FIRST" 2>/dev/null
  if [ "$built" = yes ]; then
    RAYLIB_PROOF=1 DOOM_PICO_PNG="$PNG" timeout 40 "$BIN" >"$LOG2" 2>&1 && check ok run2 || { check no run2; tail -10 "$LOG2" 2>/dev/null; }
  else check no run2; fi
  cmp -s "$FIRST" "$PNG" 2>/dev/null && check ok deterministic || check no deterministic

  echo "DOOM_PICO_CPLUS $cases $pass $fail"
  exit "$fail"
fi

# --- PLAY: real interactive E1M1 window until Esc / window close -----------
if [ ! -x "$BIN" ] || [ "$SRC/fps_main.cp" -nt "$BIN" ]; then
  if [ -x "$C" ] && build_doom; then
    echo "DOOM_PICO_PLAY built $BIN"
  else
    tail -12 "$OUT/doom_pico_plus.build.log" 2>/dev/null
    echo "DOOM_PICO_PLAY build failed" >&2
    exit 1
  fi
fi
# PLAY must never activate the deterministic proof path in the source.
unset RAYLIB_PROOF
unset DOOM_PICO_PNG
echo "DOOM_PICO_PLAY launching $BIN (Esc or close the window to quit)"
exec "$BIN"
