#!/bin/sh
# Build and run the modern C+ first-person maze shooter.
#
# PLAY (default):  sh examples/doom3d/run.sh
#   Opens a real raylib window and stays alive until Esc or window close.
#   WASD move, arrows or hold-RMB mouse look, LMB/F fire, HUD shows HP.
#
# PROOF (gate):    DOOM3D_PROOF=1 sh examples/doom3d/run.sh
#   Runs the deterministic five-frame script twice and checks the real
#   800x600 PNG, its CRC-32 and byte-for-byte repeatability.
#   Prints: DOOM3D 10 10 0
set -u
D=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
cd "$D" || exit 2
ROOT=$(CDPATH= cd -- "$D/../.." && pwd)
# Resolve the C+ compiler while the caller's PATH is still intact.
C=${CPLUS_BIN:-"$ROOT/build/c+"}
if [ ! -x "$C" ]; then C=$(command -v c+ 2>/dev/null || true); fi
export PATH=/usr/bin:/bin:/usr/sbin:/sbin:/opt/homebrew/bin
export CPLUS_CLANG=${CPLUS_CLANG:-/usr/bin/clang}
unset SDKROOT
OUT="$D/out"
mkdir -p "$OUT"
RL="$ROOT/examples/raylib"
SRC="$ROOT/examples/raylib_demos/doom3d.cp"
RP=$(cd "$RL/lib" 2>/dev/null && pwd || true)
LIBS="-L$RL/lib -Wl,-rpath,$RP -lraylib -framework CoreVideo -framework IOKit -framework Cocoa -framework QuartzCore -framework GLUT -framework OpenGL -Wno-unused-command-line-argument"
BIN="$OUT/doom3d"
PNG="$OUT/doom3d.png"
CHK="$OUT/doom3d.checksum"

MODE=${1:-}
if [ "$MODE" = proof ]; then
  DOOM3D_PROOF=1
elif [ "$MODE" = play ]; then
  :
elif [ -n "$MODE" ]; then
  echo "usage: $0 [play|proof]" >&2
  exit 2
fi

build_doom() {
  "$C" build "$SRC" --default --sanitize=none \
    -I"$ROOT" -I"$RL/include" -o "$BIN" -- $LIBS \
    >"$OUT/doom3d.build.log" 2>&1
}

if [ -n "${DOOM3D_PROOF:-}" ] || [ -n "${RAYLIB_PROOF:-}" ]; then
  pass=0; fail=0; cases=0; BYTES=0; SHA=
  check() { cases=$((cases+1)); if [ "$1" = ok ]; then pass=$((pass+1)); else fail=$((fail+1)); echo "DOOM3D FAIL $2"; fi; }

  rm -f "$BIN" "$PNG" "$CHK" "$OUT/doom3d.first.png" "$OUT/doom3d.first.checksum"
  if [ -n "$C" ] && [ -x "$C" ] && build_doom; then
    check ok build
  else
    check no build; tail -12 "$OUT/doom3d.build.log" 2>/dev/null
  fi

  if [ -x "$BIN" ]; then
    if DOOM3D_PROOF=1 timeout 30 "$BIN" >"$OUT/doom3d.run.log" 2>&1; then
      check ok run
    else
      check no run; tail -8 "$OUT/doom3d.run.log"
    fi
  else
    check no run
  fi

  [ -s "$PNG" ] && check ok png || check no png
  if [ -s "$PNG" ]; then
    MAGIC=$(head -c 4 "$PNG" | od -An -tx1 | tr -d " \n")
    [ "$MAGIC" = 89504e47 ] && check ok pngmagic || check no pngmagic
    DIM=$(python3 -c 'import struct,sys; d=open(sys.argv[1],"rb").read(24); print("%dx%d" % struct.unpack(">II", d[16:24]))' "$PNG" 2>/dev/null)
    [ "$DIM" = "800x600" ] && check ok dimensions || check no dimensions
    BYTES=$(wc -c < "$PNG" | tr -d " ")
    [ "$BYTES" -ge 15000 ] && check ok pngsize || check no pngsize
  else
    check no pngmagic; check no dimensions; check no pngsize
  fi

  grep -q 'DOOM3D_PROOF crc32=[0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f] bytes=[0-9]* kills=[1-9]' "$OUT/doom3d.run.log" 2>/dev/null \
    && check ok proofline || check no proofline

  [ -s "$CHK" ] && check ok checksumfile || check no checksumfile
  if [ -s "$PNG" ] && [ -s "$CHK" ]; then
    RECORDED=$(awk '{print $1}' "$CHK")
    ACTUAL=$(python3 -c 'import zlib,sys; print("%08x" % zlib.crc32(open(sys.argv[1],"rb").read()))' "$PNG" 2>/dev/null)
    [ "$RECORDED" = "$ACTUAL" ] && check ok checksummatch || check no checksummatch
    cp "$PNG" "$OUT/doom3d.first.png"
    cp "$CHK" "$OUT/doom3d.first.checksum"
    if [ -x "$BIN" ] && DOOM3D_PROOF=1 timeout 30 "$BIN" >"$OUT/doom3d.run2.log" 2>&1; then
      if cmp -s "$PNG" "$OUT/doom3d.first.png" && cmp -s "$CHK" "$OUT/doom3d.first.checksum"; then
        check ok deterministic
      else
        check no deterministic
      fi
    else
      check no deterministic
    fi
  else
    check no checksummatch; check no deterministic
  fi

  SHA=$(shasum -a 256 "$PNG" 2>/dev/null | awk '{print $1}')
  echo "DOOM3D_PNG $BYTES $SHA"
  echo "DOOM3D $cases $pass $fail"
  exit "$fail"
fi

# --- PLAY: real interactive window until Esc / window close ---------------
if [ ! -x "$BIN" ] || [ "$SRC" -nt "$BIN" ]; then
  if [ -n "$C" ] && [ -x "$C" ] && build_doom; then
    echo "DOOM3D_PLAY built $BIN"
  else
    tail -12 "$OUT/doom3d.build.log" 2>/dev/null
    echo "DOOM3D_PLAY build failed" >&2
    exit 1
  fi
fi
echo "DOOM3D_PLAY launching $BIN (Esc or close the window to quit)"
exec "$BIN"
