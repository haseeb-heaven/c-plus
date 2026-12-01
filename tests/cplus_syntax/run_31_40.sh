#!/bin/sh
# C+ syntax examples gate: files 031-040 (errors, exceptions and FFI).
# POSIX sh only; no Python. Each snippet is built with --default --sanitize=none,
# run, and compared byte-for-byte with its golden stdout.
# Prints: CPLUS_SYNTAX_31_40 <cases> <pass> <fail>
set -u

D=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
R=$(CDPATH= cd -- "$D/../.." && pwd)
S="$R/examples/cplus_syntax"
E="$D/expected_31_40"

if [ -n "${CPLUS_BIN:-}" ]; then
  C=$CPLUS_BIN
elif [ -n "${CPLUS_BUILD_ROOT:-}" ]; then
  if [ -x "$CPLUS_BUILD_ROOT/build/c+" ]; then
    C=$CPLUS_BUILD_ROOT/build/c+
  else
    C=$CPLUS_BUILD_ROOT/build-alpha/c+
  fi
elif [ -x "$R/build/c+" ]; then
  # build/c+ is the documented layout (README, CI, SDK install).
  C=$R/build/c+
else
  C=$R/build-alpha/c+
fi
if [ ! -x "$C" ]; then
  echo "CPLUS_SYNTAX_31_40 FAIL compiler not found: $C" >&2
  echo "CPLUS_SYNTAX_31_40 10 0 10"
  exit 1
fi
case "$C" in
  /*) ;;
  *) C=$(CDPATH= cd -- "$(dirname -- "$C")" && pwd)/$(basename -- "$C") ;;
esac

TMP=${TMPDIR:-/tmp}/cplus_syntax_31_40_$$
mkdir -p "$TMP" || exit 2
trap 'rm -rf "$TMP"' EXIT HUP INT TERM

# The gfx facades include plain-C ABI headers from stdlib/nuklear and
# stdlib/microui; neither pulls third-party UI headers into the C+ analyser.
CPATH=$R/stdlib/nuklear:$R/stdlib/microui${CPATH:+:$CPATH}
export CPATH

total=0
pass=0
fail=0
note() { echo "CPLUS_SYNTAX_31_40 note $*" >&2; }

for name in 031_TrySingleCatch 032_NestedTryCatch 033_ThrowCustomValue             034_CatchAll 035_ErrorTypeStatus 036_ErrorCategoryMessage             037_StdlibOkPattern 038_SafeCAbiWrapper 039_GfxNuklearFacade             040_GfxMicrouiFacade; do
  total=$((total + 1))
  src="$S/C+_$name.cp"
  exp="$E/C+_$name.out"
  bin="$TMP/$name.bin"
  out="$TMP/$name.out"
  log="$TMP/$name.log"

  if [ ! -f "$src" ] || [ ! -f "$exp" ]; then
    note "$name missing source or golden"
    fail=$((fail + 1))
    continue
  fi

  if ! (cd "$R" && "$C" "$src" --default --sanitize=none -o "$bin") >"$log" 2>&1; then
    note "$name build failed"
    tail -6 "$log" >&2
    fail=$((fail + 1))
    continue
  fi

  "$bin" >"$out" 2>"$log"
  rc=$?
  if [ "$rc" -ne 0 ] || [ -s "$log" ]; then
    note "$name run failed rc=$rc"
    tail -6 "$log" >&2
    fail=$((fail + 1))
    continue
  fi

  if cmp -s "$out" "$exp"; then
    pass=$((pass + 1))
  else
    note "$name golden mismatch"
    diff "$exp" "$out" >&2 || :
    fail=$((fail + 1))
  fi
done

echo "CPLUS_SYNTAX_31_40 $total $pass $fail"
[ "$fail" -eq 0 ]
