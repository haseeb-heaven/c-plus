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

# Compile-fail helper: requires compilation to fail and log to match pattern.
run_compile_fail_case() {
  case_name=$1
  src_file=$2
  expected_err=$3
  TOTAL=$((TOTAL + 1))
  if "$BIN" "$src_file" -o "$WORK/$case_name" >"$WORK/$case_name.log" 2>&1; then
    echo "FAIL negative ($case_name): unexpectedly compiled"
    FAIL=$((FAIL + 1))
  elif ! grep -q "$expected_err" "$WORK/$case_name.log"; then
    echo "FAIL negative ($case_name): missing diagnostic '$expected_err'"
    cat "$WORK/$case_name.log"
    FAIL=$((FAIL + 1))
  else
    PASS=$((PASS + 1))
  fi
}

# Positive helper: builds under default and -DCPLUS_NO_HEAP and checks stdout.
run_positive_case() {
  case_name=$1
  src_file=$2
  expected_out=$3
  shift 3
  for mode in default noheap; do
    TOTAL=$((TOTAL + 1))
    out_bin="$WORK/${case_name}_${mode}"
    if [ "$mode" = "noheap" ]; then
      if ! "$BIN" "$src_file" "$@" -DCPLUS_NO_HEAP -o "$out_bin" >"$WORK/${case_name}_${mode}.log" 2>&1; then
        echo "FAIL compile ($case_name/$mode)"
        cat "$WORK/${case_name}_${mode}.log"
        FAIL=$((FAIL + 1))
        continue
      fi
    else
      if ! "$BIN" "$src_file" "$@" -o "$out_bin" >"$WORK/${case_name}_${mode}.log" 2>&1; then
        echo "FAIL compile ($case_name/$mode)"
        cat "$WORK/${case_name}_${mode}.log"
        FAIL=$((FAIL + 1))
        continue
      fi
    fi
    actual=$("$out_bin" 2>&1)
    rc=$?
    if [ $rc -ne 0 ] || [ "$actual" != "$expected_out" ]; then
      echo "FAIL run ($case_name/$mode): rc=$rc actual='$actual' expected='$expected_out'"
      FAIL=$((FAIL + 1))
    else
      PASS=$((PASS + 1))
    fi
  done
}

# Runtime trap helper: compiles cleanly, runs, and requires non-zero exit + msg.
run_runtime_trap_case() {
  case_name=$1
  src_file=$2
  expected_err=$3
  TOTAL=$((TOTAL + 1))
  out_bin="$WORK/$case_name"
  if ! "$BIN" "$src_file" -o "$out_bin" >"$WORK/$case_name.log" 2>&1; then
    echo "FAIL compile ($case_name)"
    cat "$WORK/$case_name.log"
    FAIL=$((FAIL + 1))
    return
  fi
  actual=$("$out_bin" 2>&1)
  rc=$?
  if [ $rc -eq 0 ]; then
    echo "FAIL runtime ($case_name): expected trap, exited 0 with '$actual'"
    FAIL=$((FAIL + 1))
  elif ! printf '%s\n' "$actual" | grep -q "$expected_err"; then
    echo "FAIL runtime ($case_name): missing trap message '$expected_err' in '$actual'"
    FAIL=$((FAIL + 1))
  else
    PASS=$((PASS + 1))
  fi
}

cat <<'EOF' > "$WORK/array_oob_at.cp"
#include "stdlib/ctl/array.hp"
int main(void) {
    array<int, 5> arr = {10, 20, 30};
    size_t count = arr.length();
    int middle = arr.at(10);
    return (int)count + middle;
}
EOF
run_compile_fail_case array_oob_at "$WORK/array_oob_at.cp" "out of bounds"

cat <<'EOF' > "$WORK/array_oob_idx.cp"
#include "stdlib/ctl/array.hp"
int main(void) {
    array<int, 5> arr = {10, 20, 30};
    int m = arr[5];
    return m;
}
EOF
run_compile_fail_case array_oob_idx "$WORK/array_oob_idx.cp" "out of bounds"

cat <<'EOF' > "$WORK/array_neg_at.cp"
#include "stdlib/ctl/array.hp"
int main(void) {
    array<int, 5> arr = {10, 20, 30};
    int m = arr.at(-1);
    return m;
}
EOF
run_compile_fail_case array_neg_at "$WORK/array_neg_at.cp" "negative index"

cat <<'EOF' > "$WORK/array_neg_idx.cp"
#include "stdlib/ctl/array.hp"
int main(void) {
    array<int, 5> arr = {10, 20, 30};
    int m = arr[-1];
    return m;
}
EOF
run_compile_fail_case array_neg_idx "$WORK/array_neg_idx.cp" "negative index"

cat <<'EOF' > "$WORK/vec_neg_at.cp"
#include "stdlib/ctl/vector.hp"
int main(void) {
    vector<int> v = {1, 2};
    int m = v.at(-1);
    return m;
}
EOF
run_compile_fail_case vec_neg_at "$WORK/vec_neg_at.cp" "negative index"

cat <<'EOF' > "$WORK/vec_neg_idx.cp"
#include "stdlib/ctl/vector.hp"
int main(void) {
    vector<int> v = {1, 2};
    int m = v[-1];
    return m;
}
EOF
run_compile_fail_case vec_neg_idx "$WORK/vec_neg_idx.cp" "negative index"

cat <<'EOF' > "$WORK/inplace_vec_oob_at.cp"
#include "stdlib/ctl/vector.hp"
int main(void) {
    inplace_vector<int, 4> iv;
    int m = iv.at(4);
    return m;
}
EOF
run_compile_fail_case inplace_vec_oob_at "$WORK/inplace_vec_oob_at.cp" "out of bounds"

cat <<'EOF' > "$WORK/bad_array.cp"
#include "stdlib/ctl/array.hp"
int main(void) {
    array<int, 3> a = {1, 2, 3, 4};
    return 0;
}
EOF
run_compile_fail_case bad_array "$WORK/bad_array.cp" "too many initializers"

cat <<'EOF' > "$WORK/bad_policy.cp"
#include "stdlib/ctl/vector.hp"
int main(void) {
    vector<int, unknown_alloc> v;
    return 0;
}
EOF
run_compile_fail_case bad_policy "$WORK/bad_policy.cp" "unknown"

cat <<'EOF' > "$WORK/bad_hash_key.cp"
#include "stdlib/ctl/map.hp"
struct Pair { int a; int b; };
int main(void) {
    unordered_map<struct Pair, int> m;
    return 0;
}
EOF
run_compile_fail_case bad_hash_key "$WORK/bad_hash_key.cp" "not supported for hashing"

cat <<'EOF' > "$WORK/valid_bounds.cp"
#include "stdlib/ctl/array.hp"
#include "stdlib/ctl/map.hp"
int main(void) {
    array<int, 5> arr = {10, 20, 30};
    if (arr.length() != 5u || arr.at(4) != 0 || arr[2] != 30) return 1;
    map<int, int> m;
    m.insert({-1, 42});
    if (m.at(-1) != 42) return 2;
    printf("BOUNDS_OK\n");
    return 0;
}
EOF
run_positive_case valid_bounds "$WORK/valid_bounds.cp" "BOUNDS_OK"

cat <<'EOF' > "$WORK/runtime_array_oob_at.cp"
#include "stdlib/ctl/array.hp"
int main(void) {
    array<int, 5> arr = {10, 20, 30};
    volatile size_t bad_index = 40;
    int value = arr.at(bad_index);
    println("VALUE {}", value);
    return 0;
}
EOF
run_runtime_trap_case runtime_array_oob_at "$WORK/runtime_array_oob_at.cp" "out of bounds"

cat <<'EOF' > "$WORK/runtime_vec_oob_at.cp"
#include "stdlib/ctl/vector.hp"
int main(void) {
    vector<int> v = {10, 20};
    size_t bad_index = 9;
    int value = v.at(bad_index);
    return value;
}
EOF
run_runtime_trap_case runtime_vec_oob_at "$WORK/runtime_vec_oob_at.cp" "out of bounds"

# Compile all stdlib/ctl/*.cp modules under -DCPLUS_NO_HEAP and link end-to-end.
for mod in runtime array vector deque list map set stack queue string; do
  TOTAL=$((TOTAL + 1))
  obj="$WORK/ctl_${mod}.o"
  if ! "$BIN" -c -DCPLUS_NO_HEAP "$ROOT/stdlib/ctl/${mod}.cp" -o "$obj" >"$WORK/ctl_${mod}.log" 2>&1; then
    echo "FAIL compile CTL module: stdlib/ctl/${mod}.cp"
    cat "$WORK/ctl_${mod}.log"
    FAIL=$((FAIL + 1))
  elif nm -u "$obj" 2>/dev/null | grep -Eq ' _(malloc|calloc|realloc|free)$'; then
    echo "FAIL no-heap CTL module: stdlib/ctl/${mod}.cp"
    FAIL=$((FAIL + 1))
  else
    PASS=$((PASS + 1))
  fi
done

cat <<'EOF' > "$WORK/ctl_headers_and_sources.cp"
#include "stdlib/ctl/ctl.hp"

CPLUS_CTL_ARRAY_DEFINE(int, 4, test_arr4)
CPLUS_CTL_DEQUE_DEFINE(int, test_deq, data_stack)
CPLUS_CTL_LIST_DEFINE(int, test_lst, data_stack)
CPLUS_CTL_SET_DEFINE(int, test_set, data_stack)
CPLUS_CTL_STACK_DEFINE(int, test_stk, data_stack)
CPLUS_CTL_QUEUE_DEFINE(int, test_que, data_stack)

int main(void) {
    test_arr4_array a;
    test_arr4_init(&a);
    test_arr4_fill(&a, 7);
    test_arr4_set(&a, 2u, 99);
    if (test_arr4_length(&a) != 4u || test_arr4_at(&a, 2u) != 99) return 1;

    test_deq_deque *d = test_deq_create();
    test_deq_push_back(d, 10);
    test_deq_push_front(d, 5);
    if (test_deq_length(d) != 2u || test_deq_pop_front(d) != 5 || test_deq_pop_back(d) != 10) return 2;
    test_deq_destroy(d);

    test_lst_list *l = test_lst_create();
    test_lst_push_back(l, 11);
    test_lst_push_front(l, 3);
    if (test_lst_length(l) != 2u || test_lst_pop_front(l) != 3 || test_lst_pop_back(l) != 11) return 3;
    test_lst_destroy(l);

    test_set_set *s = test_set_create();
    test_set_insert(s, 42);
    test_set_insert(s, 42);
    if (test_set_length(s) != 1u || !test_set_contains(s, 42)) return 4;
    test_set_destroy(s);

    test_stk_stack *st = test_stk_create();
    test_stk_push(st, 77);
    if (test_stk_top(st) != 77 || test_stk_pop(st) != 77) return 5;
    test_stk_destroy(st);

    test_que_queue *q = test_que_create();
    test_que_push(q, 88);
    if (test_que_front(q) != 88 || test_que_pop(q) != 88) return 6;
    test_que_destroy(q);

    cplus_ctl_array_check_bounds(0u, 1u);
    if (cplus_ctl_vector_next_cap(4u) != 8u) return 7;
    if (cplus_ctl_deque_grow_cap(8u) != 16u) return 8;
    if (cplus_ctl_map_hash_fn("abc", 3u) == 0u) return 9;
    if (cplus_ctl_set_hash_fn("abc", 3u) == 0u) return 10;
    cplus_ctl_stack_check_nonempty(1u);
    cplus_ctl_queue_check_nonempty(1u);
    if (!cplus_ctl_string_is_space(' ')) return 11;
    if (cplus_ctl_runtime_active_policy() != -1) return 12;

    printf("CTL_FULL_OK\n");
    return 0;
}
EOF
run_positive_case ctl_headers_and_sources "$WORK/ctl_headers_and_sources.cp" "CTL_FULL_OK" \
  "$WORK/ctl_runtime.o" "$WORK/ctl_array.o" "$WORK/ctl_vector.o" \
  "$WORK/ctl_deque.o" "$WORK/ctl_list.o" "$WORK/ctl_map.o" \
  "$WORK/ctl_set.o" "$WORK/ctl_stack.o" "$WORK/ctl_queue.o" \
  "$WORK/ctl_string.o"

run_positive_case ctl_memory_safety "$ROOT/tests/cplus_stl/examples/ctl_memory_safety.cp" \
  "Name is Haseeb HM
CTL_MEMORY_SAFETY_OK"

run_positive_case template_nested_owning "$ROOT/tests/cplus_stl/examples/template_nested_owning.cp" \
  "NESTED_OWNING_OK"

echo "CPLUS_STL_MATRIX $TOTAL $PASS $FAIL"
[ "$FAIL" -eq 0 ]
