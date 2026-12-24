#!/bin/sh
# Issue #250 part G: bounded name/ABI collision gate.
#
#   sh tests/stdlib_migration/run_name_collision.sh
#
# Compiles ONE translation unit containing both library families (CHECKED _s
# plus MODERN Goose-style .hp) and checks that no duplicate definition or
# macro redefinition is emitted. Also scans every audited header for new
# macro-name overlaps. No Python, no timing claims, bounded timeouts.
# Prints MIGRATION250_NAME_COLLISION <cases> <pass> <fail>.
set -u

ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd) || exit 2
cd "$ROOT" || exit 2
export PATH=/usr/bin:/bin:/usr/sbin:/sbin:/opt/homebrew/bin:/usr/local/bin
unset SDKROOT
unset CPLUS_CLANG
. "$ROOT/scripts/portable_timeout.sh"

CPLUS=${CPLUS_BIN:-}
if [ -z "$CPLUS" ]; then
    for candidate in ./build-alpha/c+ ./build/c+; do
        if [ -x "$candidate" ]; then CPLUS=$candidate; break; fi
    done
    if [ -z "$CPLUS" ]; then CPLUS=$(command -v c+ 2>/dev/null || true); fi
fi
TU=tests/stdlib_migration/name_collision_tu.cp
OUT=build/stdlib_migration/name_collision
mkdir -p "$OUT" || exit 2

cases=0
pass=0
fail=0
record() { # record <ok|fail> <detail>
    cases=$((cases + 1))
    if [ "$1" = ok ]; then
        pass=$((pass + 1))
    else
        fail=$((fail + 1))
        printf 'NAME_COLLISION FAIL %s\n' "$2"
    fi
}

if [ ! -x "$CPLUS" ] || [ ! -f "$TU" ] || ! command -v timeout >/dev/null 2>&1; then
    printf 'NAME_COLLISION FAIL prerequisites compiler=%s tu=%s\n' "$CPLUS" "$TU"
    printf 'MIGRATION250_NAME_COLLISION 1 0 1\n'
    exit 1
fi

LOG=$OUT/check.log
INCLUDES='-I. -Iruntime/include -Istdlib -Ilibc/install-include -Ithird_party/exceptions4c'

# Case 1: both families in one TU lower and type-check with warnings as errors.
# shellcheck disable=SC2086
if timeout 180 "$CPLUS" -fsyntax-only "$TU" -Werror $INCLUDES >"$LOG" 2>&1; then
    record ok one_tu_check
else
    record fail one_tu_check
    tail -12 "$LOG"
fi

# Case 2: the compiler emitted no duplicate/conflicting definition diagnostic.
if grep -Eiq 'redefined|duplicate definition|conflicting types|multiple definition' "$LOG"; then
    record fail duplicate_definitions
    grep -Ei 'redefined|duplicate definition|conflicting types|multiple definition' "$LOG" | head -8
else
    record ok duplicate_definitions
fi

defines() { # defines <file>... -> sorted unique macro names
    grep -hE '^[[:space:]]*#[[:space:]]*define[[:space:]]+' "$@" \
        | sed -E 's/^[[:space:]]*#[[:space:]]*define[[:space:]]+([A-Za-z_][A-Za-z0-9_]*).*/\1/' \
        | LC_ALL=C sort -u
}

# Case 3: the static macro-name intersection is exactly the documented
# opt-in no-heap policy set from docs/stdlib/MIGRATION_250_NAME_AUDIT.md (N1-N4).
defines stdlib/*.hp >"$OUT/modern.defines"
defines runtime/include/cplus/*.h stdlib/safe/*.h >"$OUT/checked.defines"
LC_ALL=C comm -12 "$OUT/modern.defines" "$OUT/checked.defines" >"$OUT/intersection"
cat >"$OUT/expected_intersection" <<'EOF'
calloc
free
malloc
realloc
EOF
if diff -u "$OUT/expected_intersection" "$OUT/intersection" >"$OUT/intersection.diff" 2>&1; then
    record ok macro_intersection
else
    record fail macro_intersection
    cat "$OUT/intersection.diff"
fi

printf 'MIGRATION250_NAME_COLLISION %d %d %d\n' "$cases" "$pass" "$fail"
[ "$fail" -eq 0 ]
