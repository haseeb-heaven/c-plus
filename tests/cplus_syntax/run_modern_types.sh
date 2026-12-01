#!/bin/sh
# C+ syntax gate for modern type examples (056-060).  POSIX sh only; no Python.
# Builds each snippet with the C+ driver, runs it, and compares stdout to the
# golden files in expected_modern/.  Warnings are diagnostic-only here: the
# stdlib vector header emits one pre-existing lifetime diagnostic, so these
# builds use --no-werror (the warning is still printed to the build log).
# Prints: CPLUS_SYNTAX_MODERN <cases> <pass> <fail>
set -u

SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
ROOT_DIR=$(CDPATH= cd -- "$SCRIPT_DIR/../.." && pwd)
SOURCE_REL=examples/cplus_syntax
GOLDEN_DIR="$SCRIPT_DIR/expected_modern"

if [ -n "${CPLUS_BIN:-}" ]; then
  COMPILER=$CPLUS_BIN
elif [ -n "${CPLUS_BUILD_ROOT:-}" ]; then
  if [ -x "$CPLUS_BUILD_ROOT/build/c+" ]; then
    COMPILER=$CPLUS_BUILD_ROOT/build/c+
  else
    COMPILER=$CPLUS_BUILD_ROOT/build-alpha/c+
  fi
elif [ -x "$ROOT_DIR/build/c+" ]; then
  # build/c+ is the documented layout (README, CI, SDK install).
  COMPILER=$ROOT_DIR/build/c+
else
  COMPILER=$ROOT_DIR/build-alpha/c+
fi
if [ ! -x "$COMPILER" ]; then
  echo "CPLUS_SYNTAX_MODERN FAIL compiler not found: $COMPILER" >&2
  echo "CPLUS_SYNTAX_MODERN 5 0 5"
  exit 1
fi
case "$COMPILER" in
  /*) ;;
  *) COMPILER=$(CDPATH= cd -- "$(dirname -- "$COMPILER")" && pwd)/$(basename -- "$COMPILER") ;;
esac

WORK_DIR=${TMPDIR:-/tmp}/cplus_syntax_modern_$$
mkdir -p "$WORK_DIR" || exit 2
trap 'rm -rf "$WORK_DIR"' EXIT HUP INT TERM

cd "$ROOT_DIR" || exit 2

total=0
pass=0
fail=0
note() { echo "CPLUS_SYNTAX_MODERN note $*" >&2; }

for name in 056_Vec3d 057_Vec2d 058_StringModern 059_VectorModern 060_ModernNoRawAlloc; do
  total=$((total + 1))
  src="$SOURCE_REL/C+_$name.cp"
  exp="$GOLDEN_DIR/C+_$name.out"
  bin="$WORK_DIR/$name.bin"
  out="$WORK_DIR/$name.out"
  log="$WORK_DIR/$name.log"

  if [ ! -f "$src" ] || [ ! -f "$exp" ]; then
    note "$name missing source or golden"
    fail=$((fail + 1))
    continue
  fi

  if ! "$COMPILER" "$src" --default --no-werror --sanitize=none -I. \
        -o "$bin" >"$log" 2>&1; then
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

echo "CPLUS_SYNTAX_MODERN $total $pass $fail"
[ "$fail" -eq 0 ]
