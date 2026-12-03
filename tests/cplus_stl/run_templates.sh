#!/bin/sh
set -u

HERE=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
ROOT=$(CDPATH= cd -- "$HERE/../.." && pwd)
if [ -n "${CPLUS_BIN:-}" ]; then
  COMPILER=$CPLUS_BIN
elif [ -x "$ROOT/build/c+" ]; then
  COMPILER=$ROOT/build/c+
else
  COMPILER=$ROOT/build-alpha/c+
fi
WORK=${TMPDIR:-/tmp}/cplus_stl_templates_$$
mkdir -p "$WORK" || exit 2
trap 'rm -rf "$WORK"' EXIT HUP INT TERM
cd "$ROOT" || exit 2

fail() {
  echo "CPLUS_STL_TEMPLATES 15 0 15"
  exit 1
}

if grep -nEw 'malloc|calloc|realloc|free' \
      stdlib/cplus_stl/template_runtime.hp \
      tests/cplus_stl/examples/template_vector.cp \
      tests/cplus_stl/examples/template_map_missing.cp \
      tests/cplus_stl/examples/template_map_missing_string.cp \
      tests/cplus_stl/examples/template_string_oom.cp \
      tests/cplus_stl/examples/template_sequences.cp \
      tests/cplus_stl/examples/template_forward_list.cp \
      tests/cplus_stl/examples/template_sets.cp \
      tests/cplus_stl/examples/template_maps.cp \
      tests/cplus_stl/examples/template_bits.cp \
      tests/cplus_stl/examples/template_bits_oom.cp \
      tests/cplus_stl/examples/template_ctl_oom.cp \
      tests/cplus_stl/examples/template_nested_reject.cp \
      tests/cplus_stl/examples/template_nested_owning.cp \
      tests/cplus_stl/examples/template_issue272_output_tag.cp \
      tests/cplus_stl/examples/template_issues_273_275.cp >"$WORK/audit.log"; then
  cat "$WORK/audit.log" >&2
  fail
fi

if ! "$COMPILER" tests/cplus_stl/examples/template_vector.cp --default -I. -Ithird_party/ctl \
      -o "$WORK/template_vector" >"$WORK/build.log" 2>&1; then
  tail -20 "$WORK/build.log" >&2
  fail
fi
if nm -u "$WORK/template_vector" 2>/dev/null | \
      grep -Eq ' _(malloc|calloc|realloc|free)$'; then
  echo "template binary references a heap allocator" >&2
  fail
fi
"$WORK/template_vector" >"$WORK/out" 2>"$WORK/run.log" || {
  cat "$WORK/run.log" >&2
  fail
}
expected='TEMPLATE_VECTOR len=4 first=1.50 last=5.50 find=1 contains=0
TEMPLATE_POLICIES 7 8 1
TEMPLATE_DEFAULT len=1 first=11 get=11 popped=20 empty=0
TEMPLATE_STRING len=14 first=s last=r find=5 contains=1 value=seeb Developer popped=!
TEMPLATE_STRING_STABLE len=65 stable=1
TEMPLATE_MAP len=2 first=1 last=1 get=3.50 found=1 removed=1 keys=2,2 values=3.50,2.50 set=1,1,1
TEMPLATE_NESTED_MAP len=3 user=Haseeb second=A,5 stable=1 contains=1 removed=1 empty=0 set=1,1,1,1
TEMPLATE_SCOPE_ORDER text=1 vector=1 map=1'
actual=$(cat "$WORK/out")
if [ "$actual" != "$expected" ] || [ -s "$WORK/run.log" ]; then
  printf 'expected:\n%s\nactual:\n%s\n' "$expected" "$actual" >&2
  cat "$WORK/run.log" >&2
  fail
fi
if ! "$COMPILER" tests/cplus_stl/examples/template_map_missing.cp --default -I. -Ithird_party/ctl \
      -o "$WORK/template_map_missing" >"$WORK/missing_build.log" 2>&1; then
  tail -20 "$WORK/missing_build.log" >&2
  fail
fi
"$WORK/template_map_missing" >"$WORK/missing_out" 2>"$WORK/missing_run.log"
missing_status=$?
if [ "$missing_status" -ne 101 ] || \
      ! grep -q 'map key not found' "$WORK/missing_run.log"; then
  cat "$WORK/missing_run.log" >&2
  fail
fi
if ! "$COMPILER" tests/cplus_stl/examples/template_map_missing_string.cp --default -I. -Ithird_party/ctl \
      -o "$WORK/template_map_missing_string" >"$WORK/missing_string_build.log" 2>&1; then
  tail -20 "$WORK/missing_string_build.log" >&2
  fail
fi
"$WORK/template_map_missing_string" >"$WORK/missing_string_out" 2>"$WORK/missing_string_run.log"
missing_string_status=$?
if [ "$missing_string_status" -ne 101 ] || \
      ! grep -q 'map key not found' "$WORK/missing_string_run.log"; then
  cat "$WORK/missing_string_run.log" >&2
  fail
fi
if ! "$COMPILER" tests/cplus_stl/examples/template_string_oom.cp --default -I. -Ithird_party/ctl \
      -o "$WORK/template_string_oom" >"$WORK/oom_build.log" 2>&1; then
  tail -20 "$WORK/oom_build.log" >&2
  fail
fi
"$WORK/template_string_oom" >"$WORK/oom_out" 2>"$WORK/oom_run.log" || {
  cat "$WORK/oom_run.log" >&2
  fail
}
if [ "$(cat "$WORK/oom_out")" != "TEMPLATE_STRING_OOM refused=1" ] || \
      [ -s "$WORK/oom_run.log" ]; then
  cat "$WORK/oom_out" "$WORK/oom_run.log" >&2
  fail
fi
if "$COMPILER" tests/cplus_stl/examples/template_nested_reject.cp --default -I. -Ithird_party/ctl \
      -o "$WORK/template_nested_reject" >"$WORK/nested_reject.log" 2>&1; then
  echo "nested owning vector value was accepted" >&2
  fail
fi
if ! grep -q 'nested owning STL values are not supported in std::array' \
      "$WORK/nested_reject.log"; then
  cat "$WORK/nested_reject.log" >&2
  fail
fi
if "$COMPILER" tests/cplus_stl/examples/template_array_oob_reject.cp --default -I. -Ithird_party/ctl \
      -o "$WORK/template_array_oob_reject" >"$WORK/array_oob_reject.log" 2>&1; then
  echo "compile-time OOB STL array access was accepted" >&2
  fail
fi
if ! grep -q 'STL array index 4 is out of bounds for' \
      "$WORK/array_oob_reject.log"; then
  cat "$WORK/array_oob_reject.log" >&2
  fail
fi
if ! "$COMPILER" tests/cplus_stl/examples/template_ctl_oom.cp --default -I. -Ithird_party/ctl \
      -o "$WORK/template_ctl_oom" >"$WORK/ctl_oom_build.log" 2>&1; then
  tail -20 "$WORK/ctl_oom_build.log" >&2
  fail
fi
"$WORK/template_ctl_oom" >"$WORK/ctl_oom_out" 2>"$WORK/ctl_oom_run.log"
ctl_oom_status=$?
if [ "$ctl_oom_status" -ne 107 ] || \
      ! grep -q 'CTL allocation exhausted the STL data stack' "$WORK/ctl_oom_run.log"; then
  cat "$WORK/ctl_oom_run.log" >&2
  fail
fi
for name in sequences forward_list sets maps bits bits_oom nested_owning \
            issue272_output_tag issues_273_275; do
  src="tests/cplus_stl/examples/template_$name.cp"
  bin="$WORK/template_$name"
  if ! "$COMPILER" "$src" --default -I. -Ithird_party/ctl \
        -o "$bin" >"$WORK/$name.log" 2>&1; then
    tail -20 "$WORK/$name.log" >&2
    fail
  fi
  if nm -u "$bin" 2>/dev/null | grep -Eq ' _(malloc|calloc|realloc|free)$'; then
    echo "$name binary references a heap allocator" >&2
    fail
  fi
  "$bin" >"$WORK/$name.out" 2>"$WORK/$name.run.log" || {
    cat "$WORK/$name.run.log" >&2
    fail
  }
done
actual=$(printf '%s\n' "$(cat "$WORK/sequences.out")" \
  "$(cat "$WORK/forward_list.out")" "$(cat "$WORK/sets.out")" \
  "$(cat "$WORK/maps.out")" "$(cat "$WORK/bits.out")" \
  "$(cat "$WORK/bits_oom.out")" "$(cat "$WORK/nested_owning.out")" \
  "$(cat "$WORK/issue272_output_tag.out")" \
  "$(cat "$WORK/issues_273_275.out")")
expected='TEMPLATE_SEQUENCES fixed=1 deque=1 list=1 inplace=1 stack=1 queue=1 priority=1 hive=1
FORWARD 1
SETS 1
MAPS hashed=1 hashed_fp=1 flat=1 multi=1 swiss=1 hash=1 view=1 text=1
BITS 1
BITS_OOM 1 push=1 insert=1 len=64
NESTED_OWNING_OK
ISSUE272_OUTPUT_TAG_OK
ISSUES_273_275_OK'
if [ "$actual" != "$expected" ] || \
      [ -s "$WORK/sequences.run.log" ] || \
      [ -s "$WORK/forward_list.run.log" ] || \
      [ -s "$WORK/sets.run.log" ] || \
      [ -s "$WORK/maps.run.log" ] || \
      [ -s "$WORK/bits.run.log" ] || \
      [ -s "$WORK/bits_oom.run.log" ] || \
      [ -s "$WORK/nested_owning.run.log" ] || \
      [ -s "$WORK/issue272_output_tag.run.log" ] || \
      [ -s "$WORK/issues_273_275.run.log" ]; then
  printf 'expected:\n%s\nactual:\n%s\n' "$expected" "$actual" >&2
  cat "$WORK/sequences.run.log" "$WORK/forward_list.run.log" \
      "$WORK/sets.run.log" "$WORK/maps.run.log" "$WORK/bits.run.log" \
      "$WORK/bits_oom.run.log" "$WORK/nested_owning.run.log" \
      "$WORK/issue272_output_tag.run.log" \
      "$WORK/issues_273_275.run.log" >&2
  fail
fi
echo "CPLUS_STL_TEMPLATES 15 15 0"
