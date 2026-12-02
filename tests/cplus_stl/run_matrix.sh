#!/bin/sh
# Automated matrix verification for all 9 C+ STL containers across default,
# arena, pool, and datastack policies (plus type::unordered and type::priority),
# including -DCPLUS_NO_HEAP and compile-fail policy/capacity checks.
set -u

ROOT=$(CDPATH='' cd -- "$(dirname -- "$0")/../.." && pwd)
BIN=${CPLUS_BIN:-$ROOT/build/c+}
WORK=${TMPDIR:-/tmp}/cplus_stl_matrix_$$
mkdir -p "$WORK"
trap 'rm -rf "$WORK"' EXIT

TOTAL=0
PASS=0
FAIL=0

run_matrix_case() {
  name=$1
  expected=$2
  src="$ROOT/examples/cplus_stl/matrix/${name}_allocators.cp"

  for mode in default noheap; do
    TOTAL=$((TOTAL + 1))
    out_bin="$WORK/${name}_${mode}"
    if [ "$mode" = "noheap" ]; then
      if ! "$BIN" "$src" -DCPLUS_NO_HEAP -o "$out_bin" >"$WORK/${name}_${mode}.log" 2>&1; then
        echo "FAIL compile ($mode): $src"
        cat "$WORK/${name}_${mode}.log"
        FAIL=$((FAIL + 1))
        continue
      fi
    else
      if ! "$BIN" "$src" -o "$out_bin" >"$WORK/${name}_${mode}.log" 2>&1; then
        echo "FAIL compile ($mode): $src"
        cat "$WORK/${name}_${mode}.log"
        FAIL=$((FAIL + 1))
        continue
      fi
    fi

    actual=$("$out_bin" 2>&1)
    rc=$?
    if [ $rc -ne 0 ] || [ "$actual" != "$expected" ]; then
      echo "FAIL run ($mode): $src rc=$rc actual='$actual' expected='$expected'"
      FAIL=$((FAIL + 1))
    else
      PASS=$((PASS + 1))
    fi
  done
}

run_matrix_case array  ARRAY_MATRIX_OK
run_matrix_case vector VECTOR_MATRIX_OK
run_matrix_case list   LIST_MATRIX_OK
run_matrix_case deque  DEQUE_MATRIX_OK
run_matrix_case map    MAP_MATRIX_OK
run_matrix_case set    SET_MATRIX_OK
run_matrix_case string STRING_MATRIX_OK
run_matrix_case stack  STACK_MATRIX_OK
run_matrix_case queue  QUEUE_MATRIX_OK

# Compile-fail negative checks
TOTAL=$((TOTAL + 1))
cat <<'EOF' > "$WORK/bad_array.cp"
#include "stdlib/cplus_stl/stl.hp"
int main(void) {
    array<int, 3> a = {1, 2, 3, 4};
    return 0;
}
EOF
if "$BIN" "$WORK/bad_array.cp" -o "$WORK/bad_array" >"$WORK/bad_array.log" 2>&1; then
  echo "FAIL negative: excess array initializer unexpectedly compiled"
  FAIL=$((FAIL + 1))
else
  PASS=$((PASS + 1))
fi

TOTAL=$((TOTAL + 1))
cat <<'EOF' > "$WORK/bad_policy.cp"
#include "stdlib/cplus_stl/vector.hp"
int main(void) {
    vector<int, unknown_alloc> v;
    return 0;
}
EOF
if "$BIN" "$WORK/bad_policy.cp" -o "$WORK/bad_policy" >"$WORK/bad_policy.log" 2>&1; then
  echo "FAIL negative: unknown allocator policy unexpectedly compiled"
  FAIL=$((FAIL + 1))
else
  PASS=$((PASS + 1))
fi

echo "CPLUS_STL_MATRIX $TOTAL $PASS $FAIL"
[ "$FAIL" -eq 0 ]
