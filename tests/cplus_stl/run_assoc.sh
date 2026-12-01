#!/bin/sh
# C+ STL associative-container gate (12 extension headers).
#
# Builds each examples/cplus_stl/assoc_*.cp example in default mode, runs it,
# and compares stdout byte-for-byte with tests/cplus_stl/expected_assoc/*.out.
# No shim object is needed: the .hp headers are self-contained and use the
# thread-local DataStack through stdlib/stl/assoc_store.hp (no malloc/free).
# POSIX sh only; no Python.  Final line: CPLUS_STL_ASSOC <cases> <pass> <fail>
set -u

SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
ROOT_DIR=$(CDPATH= cd -- "$SCRIPT_DIR/../.." && pwd)
SOURCE_REL=examples/cplus_stl
GOLDEN_DIR="$SCRIPT_DIR/expected_assoc"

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
  echo "CPLUS_STL_ASSOC FAIL compiler not found: $COMPILER" >&2
  echo "CPLUS_STL_ASSOC 12 0 12"
  exit 1
fi
case "$COMPILER" in
  /*) ;;
  *) COMPILER=$(CDPATH= cd -- "$(dirname -- "$COMPILER")" && pwd)/$(basename -- "$COMPILER") ;;
esac

WORK_DIR=${TMPDIR:-/tmp}/cplus_stl_assoc_$$
mkdir -p "$WORK_DIR" || exit 2
trap 'rm -rf "$WORK_DIR"' EXIT HUP INT TERM

cd "$ROOT_DIR" || exit 2
total=0
pass=0
fail=0
note() { echo "CPLUS_STL_ASSOC note $*" >&2; }

for name in assoc_set assoc_multiset assoc_map assoc_unordered_set \
            assoc_unordered_map assoc_flat_set assoc_flat_multiset \
            assoc_flat_map assoc_flat_multimap assoc_btree_set \
            assoc_swiss_map assoc_hash_map; do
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

  if ! "$COMPILER" "$src" --default --sanitize=none -I. -o "$bin" \
        >"$log" 2>&1; then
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

echo "CPLUS_STL_ASSOC $total $pass $fail"
[ "$fail" -eq 0 ]
