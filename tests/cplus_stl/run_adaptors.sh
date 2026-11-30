#!/bin/sh
# C+ gate for the four adaptor-container examples.  The CTL-backed C ABI shim
# is built once in --legacy-c mode; every container byte comes from the thread
# DataStack.  Examples build in normal --default mode and run with byte-exact
# golden stdout.  POSIX sh only; prints CPLUS_STL_ADAPTORS <cases> <pass> <fail>.
set -u

SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
ROOT_DIR=$(CDPATH= cd -- "$SCRIPT_DIR/../.." && pwd)
SOURCE_REL=examples/cplus_stl
GOLDEN_DIR="$SCRIPT_DIR/expected"

if [ -n "${CPLUS_BIN:-}" ]; then
  COMPILER=$CPLUS_BIN
elif [ -n "${CPLUS_BUILD_ROOT:-}" ]; then
  COMPILER=$CPLUS_BUILD_ROOT/build-alpha/c+
elif [ -x "$ROOT_DIR/build/c+" ]; then
  COMPILER=$ROOT_DIR/build/c+
else
  COMPILER=$ROOT_DIR/build-alpha/c+
fi
if [ ! -x "$COMPILER" ]; then
  echo "CPLUS_STL_ADAPTORS FAIL compiler not found: $COMPILER" >&2
  echo "CPLUS_STL_ADAPTORS 4 0 4"
  exit 1
fi
case "$COMPILER" in
  /*) ;;
  *) COMPILER=$(CDPATH= cd -- "$(dirname -- "$COMPILER")" && pwd)/$(basename -- "$COMPILER") ;;
esac

WORK_DIR=${TMPDIR:-/tmp}/cplus_stl_adaptors_$$
mkdir -p "$WORK_DIR" || exit 2
trap 'rm -rf "$WORK_DIR"' EXIT HUP INT TERM
cd "$ROOT_DIR" || exit 2

total=0
pass=0
fail=0
note() { echo "CPLUS_STL_ADAPTORS note $*" >&2; }

for shim in adaptor_shim adaptor_shim_ops; do
  if ! "$COMPILER" "$SOURCE_REL/$shim.cp" --legacy-c --sanitize=none \
        -I. -Ithird_party/ctl -I"$SOURCE_REL" -c -o "$WORK_DIR/$shim.o" \
        >"$WORK_DIR/$shim.log" 2>&1; then
    note "$shim build failed"
    tail -6 "$WORK_DIR/$shim.log" >&2
    echo "CPLUS_STL_ADAPTORS 4 0 4"
    exit 1
  fi
done

for name in adaptor_stack adaptor_queue adaptor_priority_queue adaptor_hive; do
  total=$((total + 1))
  src="$SOURCE_REL/$name.cp"
  exp="$GOLDEN_DIR/$name.out"
  bin="$WORK_DIR/$name.bin"
  out="$WORK_DIR/$name.out"
  log="$WORK_DIR/$name.log"
  if [ ! -f "$src" ] || [ ! -f "$exp" ]; then
    note "$name missing source or golden"
    fail=$((fail + 1))
    continue
  fi
  if ! "$COMPILER" "$src" --default --sanitize=none \
        -I. -Ithird_party/ctl -I"$SOURCE_REL" \
        "$WORK_DIR/adaptor_shim.o" "$WORK_DIR/adaptor_shim_ops.o" \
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

echo "CPLUS_STL_ADAPTORS $total $pass $fail"
[ "$fail" -eq 0 ]
