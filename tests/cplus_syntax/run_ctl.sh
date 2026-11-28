#!/bin/sh
# C+ syntax gate for vendored CTL examples (051-055).  CTL is plain C with raw
# realloc/free, so the host programs are built in legacy-C mode; the C+ RAII
# wrappers, managed allocations and datastack scopes are still lowered.
# POSIX sh only; no Python.  Prints: CPLUS_SYNTAX_CTL <cases> <pass> <fail>
set -u

SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
ROOT_DIR=$(CDPATH= cd -- "$SCRIPT_DIR/../.." && pwd)
SOURCE_REL=examples/cplus_syntax
GOLDEN_DIR="$SCRIPT_DIR/expected_ctl"

if [ -n "${CPLUS_BIN:-}" ]; then
  COMPILER=$CPLUS_BIN
elif [ -n "${CPLUS_BUILD_ROOT:-}" ]; then
  COMPILER=$CPLUS_BUILD_ROOT/build-alpha/c+
else
  COMPILER=$ROOT_DIR/build-alpha/c+
fi
if [ ! -x "$COMPILER" ]; then
  echo "CPLUS_SYNTAX_CTL FAIL compiler not found: $COMPILER" >&2
  echo "CPLUS_SYNTAX_CTL 5 0 5"
  exit 1
fi
case "$COMPILER" in
  /*) ;;
  *) COMPILER=$(CDPATH= cd -- "$(dirname -- "$COMPILER")" && pwd)/$(basename -- "$COMPILER") ;;
esac

WORK_DIR=${TMPDIR:-/tmp}/cplus_syntax_ctl_$$
mkdir -p "$WORK_DIR" || exit 2
trap 'rm -rf "$WORK_DIR"' EXIT HUP INT TERM

cd "$ROOT_DIR" || exit 2

total=0
pass=0
fail=0
note() { echo "CPLUS_SYNTAX_CTL note $*" >&2; }

for name in 051_CTLVector 052_CTLString 053_CTLDeque 054_CTLMap 055_CTLScopedHybrid; do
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

  if ! "$COMPILER" "$src" --legacy-c --sanitize=none -I. -Ithird_party/ctl \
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

echo "CPLUS_SYNTAX_CTL $total $pass $fail"
[ "$fail" -eq 0 ]
