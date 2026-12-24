#!/bin/sh
# Issue #250 part F bounded gate for the MODERN data-stack boundary example.
# Builds from source under a hard bound, runs under a hard bound, and compares
# stdout byte-for-byte with a fixed transcript. Prints:
#   MODERN_DATASTACK_TEST <cases> <pass> <fail>
# Nothing here masks a failure: every failed case increments `fail`.
set -u
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
cd "$ROOT" || exit 2
export PATH=/usr/bin:/bin:/usr/sbin:/sbin:/opt/homebrew/bin
unset SDKROOT
unset CPLUS_CLANG
. "$ROOT/scripts/portable_timeout.sh"

D=examples/stdlib_migration
S=build/stdlib_migration
mkdir -p "$S" || exit 2
: > "$S/out"
: > "$S/err"

pass=0; fail=0; cases=0
ck() {
    cases=$((cases + 1))
    if [ "$1" -eq 0 ]; then
        pass=$((pass + 1))
    else
        fail=$((fail + 1))
        echo "MODERN_DATASTACK_TEST FAIL $2"
    fi
}

if [ ! -x build/c+ ] || [ ! -f build/libc/libcplus_hardened.a ]; then
    echo "MODERN_DATASTACK_TEST FAIL prerequisite"
    echo "MODERN_DATASTACK_TEST 1 0 1"
    exit 1
fi

cat > "$S/expected.txt" <<'EOF'
MODERN_DS thread_stack yes
MODERN_DS scratch_bump yes
MODERN_DS bump_aligned_zeroed yes
MODERN_DS bump_advanced yes
MODERN_DS one_store_release yes
MODERN_DS nested_release yes
MODERN_DS error_refusal yes
MODERN_DS error_clear yes
MODERN_DS arena_scoped_take yes
MODERN_DS arena_raii_drop yes
MODERN_DS tracked_take yes
MODERN_DS rewind_refused yes
MODERN_DS tracked_release yes
MODERN_DS rewind_after_release yes
MODERN_DS pool_growth_stable_handle yes
MODERN_DS stale_ref_refused yes
MODERN_DS double_free_refused yes
MODERN_DS_OK
EOF

if timeout 300 ./build/c+ "$D/modern_datastack.cp" --default \
      --no-werror --sanitize=none -I. -o "$S/modern_datastack" \
      -- build/libc/libcplus_hardened.a >"$S/build.log" 2>&1; then
    ck 0 build
else
    ck 1 build
    tail -8 "$S/build.log"
fi

rc=0
if [ -x "$S/modern_datastack" ]; then
    timeout 30 "$S/modern_datastack" >"$S/out" 2>"$S/err" || rc=$?
else
    rc=125
fi
ck "$rc" run

if cmp -s "$S/out" "$S/expected.txt"; then
    ck 0 stdout
else
    ck 1 stdout
    diff -u "$S/expected.txt" "$S/out" | head -20
fi

if [ ! -s "$S/err" ]; then
    ck 0 stderr
else
    ck 1 stderr
    head -8 "$S/err"
fi

echo "MODERN_DATASTACK_TEST $cases $pass $fail"
[ "$fail" -eq 0 ]
