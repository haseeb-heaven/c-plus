#!/bin/sh
# C+ STL old/new side-by-side gate: build and run each example, compare exact
# stdout and require empty stderr.  POSIX sh only; no Python.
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

# The policy-aware sequence and adaptor classes are backed by the vendored CTL
# through one-time legacy-C shims.  Build the three object files once, then
# link only the objects each example needs.  Nothing in user code calls the
# process heap; storage comes from the thread DataStack.
build_obj() {
  name=$1; mode=$2; shift 2
  if ! "$COMPILER" "$SOURCE_REL/$name.cp" "$mode" --sanitize=none \
        -I. -Ithird_party/ctl -I"$SOURCE_REL" -c -o "$WORK_DIR/$name.o" \
        >"$WORK_DIR/$name.build.log" 2>&1; then
    note "$name shim build failed"
    tail -6 "$WORK_DIR/$name.build.log" >&2
    return 1
  fi
}
if ! build_obj seq_ctl_shim --legacy-c ||
   ! build_obj adaptor_shim --legacy-c ||
   ! build_obj adaptor_shim_ops --legacy-c ||
   ! "$COMPILER" stdlib/cplus_stl/seq_runtime.cp --default --sanitize=none \
        -I. -c -o "$WORK_DIR/seq_runtime.o" \
        >"$WORK_DIR/seq_runtime.build.log" 2>&1; then
  echo "CPLUS_STL_OLDNEW 15 0 15"
  exit 1
fi

SEQ_OBJS="$WORK_DIR/seq_runtime.o $WORK_DIR/seq_ctl_shim.o"
ADAPTOR_OBJS="$WORK_DIR/adaptor_shim.o $WORK_DIR/adaptor_shim_ops.o"
extra_objs() {
  case "$1" in
    vector|array|deque|list|forward_list) printf '%s' "$SEQ_OBJS" ;;
    stack|queue|priority_queue) printf '%s' "$ADAPTOR_OBJS" ;;
    string|span_string_view) printf '%s' "$WORK_DIR/seq_runtime.o" ;;
  esac
}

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
  out="$WORK_DIR/$name.out"
  err="$WORK_DIR/$name.err"
  log="$WORK_DIR/$name.log"

  if [ ! -f "$src" ] || [ ! -f "$exp" ]; then
    note "$name missing source or golden"
    fail=$((fail + 1))
    continue
  fi

  objs=$(extra_objs "$name")
  if ! "$COMPILER" "$src" --default --no-werror --sanitize=none -I. \
        $objs -o "$bin" >"$log" 2>&1; then
    note "$name build failed"
    tail -6 "$log" >&2
    fail=$((fail + 1))
    continue
  fi

  "$bin" >"$out" 2>"$err"
  rc=$?
  if [ "$rc" -ne 0 ] || [ -s "$err" ]; then
    note "$name run failed rc=$rc"
    tail -6 "$err" >&2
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
