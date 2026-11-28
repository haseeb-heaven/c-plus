#!/bin/sh
# Build and verify the modern C+ raycasting FPS (E1M1).
# Prints: DOOM_PICO_CPLUS <cases> <pass> <fail>
set -u
D=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
cd "$D" || exit 2
export PATH=/usr/bin:/bin:/usr/sbin:/sbin:/opt/homebrew/bin
export CPLUS_CLANG=/usr/bin/clang
unset SDKROOT
ROOT=$(CDPATH= cd -- "$D/../.." && pwd)
SRC="$ROOT/examples/doom_pico_cplus"
OUT="$D/out"
SHOTS="$D/screenshots"
mkdir -p "$OUT" "$SHOTS"
C=$(printenv CPLUS_BIN 2>/dev/null)
[ -n "$C" ] || C="$ROOT/build/c+"
RL="$ROOT/examples/raylib"
RP=$(cd "$RL/lib" && pwd)
LIBS="-L$RP -Wl,-rpath,$RP -lraylib -framework CoreVideo -framework IOKit -framework Cocoa -framework QuartzCore -framework GLUT -framework OpenGL -Wno-unused-command-line-argument"
BIN="$OUT/doom_pico_plus"
PNG="$SHOTS/doom_pico_plus.png"
FIRST="$OUT/doom_pico_plus.first.png"
LOG="$OUT/doom_pico_plus.run.log"
LOG2="$OUT/doom_pico_plus.run2.log"

pass=0; fail=0; cases=0
check() { cases=$((cases+1)); if [ "$1" = ok ]; then pass=$((pass+1)); else fail=$((fail+1)); echo "DOOM_PICO_CPLUS FAIL $2"; fi; }

rm -f "$BIN" "$PNG" "$FIRST" "$LOG" "$LOG2"
built=no
if [ -x "$C" ] && "$C" build "$SRC/fps_main.cp" --default --sanitize=none -I"$ROOT" -I"$SRC" -I"$RL/include" -o "$BIN" -- $LIBS >"$OUT/doom_pico_plus.build.log" 2>&1; then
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
BYTES=$(wc -c < "$PNG" 2>/dev/null | tr -d '[:space:]')
[ -n "$BYTES" ] && [ "$BYTES" -gt 2000 ] && check ok pngsize || check no pngsize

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
[ "$fail" -eq 0 ]
