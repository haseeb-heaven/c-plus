#!/bin/sh
# C+ STL old/new side-by-side gate: build and run each literal-template example
# twice, require deterministic exact stdout and empty stderr, and reject heap
# allocator symbols. POSIX sh only; no Python.
# Prints: CPLUS_STL_OLDNEW <cases> <pass> <fail>
set -u

SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
ROOT_DIR=$(CDPATH= cd -- "$SCRIPT_DIR/../.." && pwd)
SOURCE_REL=examples/cplus_stl
GOLDEN_DIR="$SCRIPT_DIR/expected_oldnew"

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
  echo "CPLUS_STL_OLDNEW FAIL compiler not found: $COMPILER" >&2
  echo "CPLUS_STL_OLDNEW 15 0 15"
  exit 1
fi
case "$COMPILER" in
  /*) ;;
  *) COMPILER=$(CDPATH= cd -- "$(dirname -- "$COMPILER")" && pwd)/$(basename -- "$COMPILER") ;;
esac

WORK_DIR=${TMPDIR:-/tmp}/cplus_stl_oldnew_$$
mkdir -p "$WORK_DIR" || exit 2
trap 'rm -rf "$WORK_DIR"' EXIT HUP INT TERM

cd "$ROOT_DIR" || exit 2

# Literal C+ templates are self-contained: the compiler emits their CTL and
# DataStack runtime support, so this gate links no legacy shim objects.

total=0
pass=0
fail=0
note() { echo "CPLUS_STL_OLDNEW note $*" >&2; }

for name in vector string array deque list forward_list set map unordered_set \
            unordered_map stack queue priority_queue span_string_view flat_map_flat_set; do
  total=$((total + 1))
  src="$SOURCE_REL/$name.cp"
  exp="$GOLDEN_DIR/$name.out"
  bin="$WORK_DIR/$name.bin"
  out="$WORK_DIR/$name.1.out"
  out2="$WORK_DIR/$name.2.out"
  err="$WORK_DIR/$name.err"
  log="$WORK_DIR/$name.log"

  if [ ! -f "$src" ] || [ ! -f "$exp" ]; then
    note "$name missing source or golden"
    fail=$((fail + 1))
    continue
  fi

  if ! "$COMPILER" "$src" --default --sanitize=none -I. -Ithird_party/ctl \
        -o "$bin" >"$log" 2>&1; then
    note "$name build failed"
    tail -6 "$log" >&2
    fail=$((fail + 1))
    continue
  fi
  if nm -u "$bin" 2>/dev/null | grep -Eq ' _(malloc|calloc|realloc|free)$'; then
    note "$name binary references a heap allocator"
    fail=$((fail + 1))
    continue
  fi

  "$bin" >"$out" 2>"$err"
  rc=$?
  "$bin" >"$out2" 2>"$WORK_DIR/$name.2.err"
  rc2=$?
  if [ "$rc" -ne 0 ] || [ "$rc2" -ne 0 ] || \
        [ -s "$err" ] || [ -s "$WORK_DIR/$name.2.err" ]; then
    note "$name run failed rc=$rc/$rc2"
    tail -6 "$err" >&2
    fail=$((fail + 1))
    continue
  fi
  if ! cmp -s "$out" "$out2"; then
    note "$name nondeterministic output"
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

echo "CPLUS_STL_OLDNEW $total $pass $fail"
[ "$fail" -eq 0 ]
