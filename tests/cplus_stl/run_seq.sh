#!/bin/sh
# C+ STL SEQUENCE gate (vector/array/deque/list/forward_list/inplace_vector/
# bit_vector).  Vendored CTL lives in one legacy-C ABI shim whose storage is
# DataStack bumps; the seven examples build in --default mode.
# POSIX sh only; no Python.  Prints: CPLUS_STL_SEQ <cases> <pass> <fail>
set -u

SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
ROOT_DIR=$(CDPATH= cd -- "$SCRIPT_DIR/../.." && pwd)
SOURCE_REL=examples/cplus_stl
GOLDEN_DIR="$SCRIPT_DIR/expected_seq"

if [ -n "${CPLUS_BIN:-}" ]; then
  COMPILER=$CPLUS_BIN
elif [ -n "${CPLUS_BUILD_ROOT:-}" ]; then
  COMPILER=$CPLUS_BUILD_ROOT/build-alpha/c+
else
  COMPILER=$ROOT_DIR/build-alpha/c+
  if [ ! -x "$COMPILER" ]; then
    # Worktree: reuse an existing build-alpha/c+ from a sibling worktree.
    for worktree in $(git -C "$ROOT_DIR" worktree list --porcelain 2>/dev/null \
        | sed -n 's/^worktree //p'); do
      if [ -x "$worktree/build-alpha/c+" ]; then
        COMPILER=$worktree/build-alpha/c+
        break
      fi
    done
  fi
fi
if [ ! -x "$COMPILER" ]; then
  echo "CPLUS_STL_SEQ FAIL compiler not found: $COMPILER" >&2
  echo "CPLUS_STL_SEQ 7 0 7"
  exit 1
fi
case "$COMPILER" in
  /*) ;;
  *) COMPILER=$(CDPATH= cd -- "$(dirname -- "$COMPILER")" && pwd)/$(basename -- "$COMPILER") ;;
esac

WORK_DIR=${TMPDIR:-/tmp}/cplus_stl_seq_$$
mkdir -p "$WORK_DIR" || exit 2
trap 'rm -rf "$WORK_DIR"' EXIT HUP INT TERM

cd "$ROOT_DIR" || exit 2

total=0
pass=0
fail=0
note() { echo "CPLUS_STL_SEQ note $*" >&2; }

SHIM_OBJ="$WORK_DIR/seq_shim.o"
if ! "$COMPILER" "$SOURCE_REL/seq_ctl_shim.cp" --legacy-c --sanitize=none \
      -I. -Ithird_party/ctl -c -o "$SHIM_OBJ" >"$WORK_DIR/shim.log" 2>&1; then
  note "CTL shim build failed"
  tail -6 "$WORK_DIR/shim.log" >&2
  echo "CPLUS_STL_SEQ 7 0 7"
  exit 1
fi

RUNTIME_OBJ="$WORK_DIR/seq_runtime.o"
if ! "$COMPILER" stdlib/cplus_stl/seq_runtime.cp --default --sanitize=none \
      -I. -c -o "$RUNTIME_OBJ" >"$WORK_DIR/runtime.log" 2>&1; then
  note "DataStack runtime build failed"
  tail -6 "$WORK_DIR/runtime.log" >&2
  echo "CPLUS_STL_SEQ 7 0 7"
  exit 1
fi

for name in vector array deque list forward_list inplace_vector bit_vector; do
  total=$((total + 1))
  src="$SOURCE_REL/seq_$name.cp"
  exp="$GOLDEN_DIR/seq_$name.out"
  bin="$WORK_DIR/seq_$name.bin"
  out="$WORK_DIR/seq_$name.out"
  log="$WORK_DIR/seq_$name.log"

  if [ ! -f "$src" ] || [ ! -f "$exp" ]; then
    note "$name missing source or golden"
    fail=$((fail + 1))
    continue
  fi

  if ! "$COMPILER" "$src" --default --sanitize=none -I. \
        "$RUNTIME_OBJ" "$SHIM_OBJ" -o "$bin" >"$log" 2>&1; then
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

echo "CPLUS_STL_SEQ $total $pass $fail"
[ "$fail" -eq 0 ]
