#!/bin/sh
# Build and verify the modern C+ first-person 3D maze shooter.
# Prints: DOOM3D <cases> <pass> <fail>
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
RL="$ROOT/examples/raylib"
RP=$(cd "$RL/lib" && pwd)
LIBS="-L$RL/lib -Wl,-rpath,$RP -lraylib -framework CoreVideo -framework IOKit -framework Cocoa -framework QuartzCore -framework GLUT -framework OpenGL -Wno-unused-command-line-argument"
BIN="$OUT/doom3d"
PNG="$OUT/doom3d.png"
CHK="$OUT/doom3d.checksum"
rm -f "$BIN" "$PNG" "$CHK" "$OUT/doom3d.first.png" "$OUT/doom3d.first.checksum"

pass=0; fail=0; cases=0
check() { cases=$((cases+1)); if [ "$1" = ok ]; then pass=$((pass+1)); else fail=$((fail+1)); echo "DOOM3D FAIL $2"; fi; }

if [ -x "$C" ] && "$C" build "$D/doom3d.cp" --default --sanitize=none \
   -I"$ROOT" -I"$RL/include" -o "$BIN" -- $LIBS >"$OUT/doom3d.build.log" 2>&1; then
  check ok build
else
  check no build; tail -12 "$OUT/doom3d.build.log" 2>/dev/null
fi

if [ -x "$BIN" ]; then
  if RAYLIB_PROOF=1 timeout 30 "$BIN" >"$OUT/doom3d.run.log" 2>&1; then check ok run
  else check no run; tail -8 "$OUT/doom3d.run.log"; fi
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
  if [ -x "$BIN" ] && RAYLIB_PROOF=1 timeout 30 "$BIN" >"$OUT/doom3d.run2.log" 2>&1; then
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

echo "DOOM3D $cases $pass $fail"
[ "$fail" -eq 0 ]
