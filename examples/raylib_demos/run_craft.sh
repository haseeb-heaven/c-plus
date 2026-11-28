#!/bin/sh
# Build and verify the C+ voxel gameplay port in deterministic proof mode.
# Prints: CRAFT_CPLUS <cases> <pass> <fail>
set -u
D=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
cd "$D" || exit 2
export PATH=/usr/bin:/bin:/usr/sbin:/sbin:/opt/homebrew/bin
export CPLUS_CLANG=/usr/bin/clang
unset SDKROOT
OUT="$D/out"
mkdir -p "$OUT"
ROOT=$(CDPATH= cd -- "$D/../.." && pwd)
C=${CPLUS_BIN:-"$ROOT/build/c+"}
if [ ! -x "$C" ]; then C=$(command -v c+ 2>/dev/null || true); fi
RL="$ROOT/examples/raylib"
CRAFT="$ROOT/examples/craft_cplus"
RP=$(cd "$RL/lib" 2>/dev/null && pwd || true)
LIBS="-L$RL/lib -Wl,-rpath,$RP -lraylib -lm -framework CoreVideo -framework IOKit -framework Cocoa -framework QuartzCore -framework GLUT -framework OpenGL -Wno-unused-command-line-argument"
SRC="$CRAFT/voxel_noise.cp $CRAFT/voxel_world.cp $CRAFT/voxel_gameplay.cp $CRAFT/voxel_main.cp"
BIN="$OUT/craft"
PNG="$OUT/craft.png"
HASHFILE="$OUT/craft.hash"
LOG="$OUT/craft.run.log"
pass=0; fail=0; cases=0
check() { cases=$((cases+1)); if [ "$1" = ok ]; then pass=$((pass+1)); else fail=$((fail+1)); echo "CRAFT_CPLUS FAIL $2"; fi; }

rm -f "$BIN" "$PNG" "$HASHFILE" "$LOG"
if [ -n "$C" ] && [ -x "$C" ] && "$C" build $SRC --default --sanitize=none \
    -I"$CRAFT" -I"$RL/include" -o "$BIN" -- $LIBS >"$OUT/craft.build.log" 2>&1; then
  check ok build-craft
else
  check no build-craft
  tail -12 "$OUT/craft.build.log" 2>/dev/null
  echo "CRAFT_CPLUS $cases $pass $fail"
  [ "$fail" -eq 0 ]
fi

if RAYLIB_PROOF=1 timeout 60 "$BIN" >"$LOG" 2>&1; then
  check ok run-craft
else
  check no run-craft
  tail -12 "$LOG" 2>/dev/null
fi

if [ -s "$PNG" ]; then check ok png-craft; else check no png-craft; fi
MAGIC=$(head -c 4 "$PNG" 2>/dev/null | od -An -tx1 | tr -d " \n")
if [ "$MAGIC" = 89504e47 ]; then check ok pngmagic-craft; else check no pngmagic-craft; fi
PB=$(wc -c < "$PNG" 2>/dev/null | tr -d " ")
if [ -n "$PB" ] && [ "$PB" -ge 4096 ]; then check ok pngsize-craft; else check no pngsize-craft; fi

FH=$(head -1 "$HASHFILE" 2>/dev/null | tr -d "\r\n ")
case "$FH" in
  ???????? ) check ok hashfile-craft ;;
  * ) check no hashfile-craft ;;
esac

if grep -q "CRAFT_PROOF frames= *4" "$LOG" 2>/dev/null && grep -q " hits=" "$LOG" 2>/dev/null; then
  check ok proofline-craft
else
  check no proofline-craft
fi
LH=$(sed -n 's/.* hash= *\([0-9a-f][0-9a-f]*\).*/\1/p' "$LOG" 2>/dev/null | head -1)
if [ -n "$LH" ] && [ "$LH" = "$FH" ]; then check ok hashmatch-craft; else check no hashmatch-craft; fi

# FPS controls are exercised through the same handlers as live input.
if grep -q 'CONTROLS look=' "$LOG" 2>/dev/null; then
  check ok control-line-craft
else
  check no control-line-craft
fi
if grep -Eq 'CONTROLS look=[1-9][0-9]* move=[1-9][0-9]* jump=[1-9][0-9]* edit=[1-9][0-9]* select=[1-9][0-9]* fly=[1-9][0-9]* ortho=[1-9][0-9]* firstperson=1 pointerlock=1 projection=perspective' "$LOG" 2>/dev/null; then
  check ok fps-controls-craft
else
  check no fps-controls-craft
fi

SHA=$(shasum -a 256 "$PNG" 2>/dev/null | awk '{print $1}')
echo "CRAFT_PNG $PB $SHA"
echo "CRAFT_CPLUS $cases $pass $fail"
[ "$fail" -eq 0 ]
