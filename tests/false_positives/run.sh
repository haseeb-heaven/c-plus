#!/bin/sh
# False-positive regression corpus A.
#
# Every program in producer_a/ uses a safe C idiom that C+ DEFAULT mode must
# accept.  Diagnostics are classified by severity: a line containing
# ': error:' fails the case and is reported below; ': warning:' diagnostics
# are allowed because DEFAULT mode warns when an extent cannot be verified.
#
# Usage: tests/false_positives/run.sh
# The compiler may be overridden with CPLUS / CPLUS_BIN (default: build/c+).

set -u

ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
CORPUS="$ROOT/tests/false_positives/producer_a"
DEFAULT_CPLUS="$ROOT/build/c+"
if [ ! -x "$DEFAULT_CPLUS" ] && [ -x "$ROOT/build-alpha/c+" ]; then
    DEFAULT_CPLUS="$ROOT/build-alpha/c+"
fi
CPLUS=${CPLUS:-${CPLUS_BIN:-"$DEFAULT_CPLUS"}}

if [ ! -x "$CPLUS" ]; then
    echo "error: C+ compiler not found at $CPLUS" >&2
    exit 2
fi

TMPDIR=${TMPDIR:-/tmp}
WORK="$TMPDIR/fp_corpus_a.$$"
mkdir -p "$WORK" || exit 2
trap 'rm -rf "$WORK"' 0 1 2 15

CASES=0
PASS=0
FAIL=0

for src in "$CORPUS"/*.c; do
    [ -f "$src" ] || continue
    name=$(basename "$src" .c)
    log="$WORK/$name.log"
    CASES=$((CASES + 1))

    "$CPLUS" --default --sanitize=none --no-werror "$src" -o "$WORK/$name" \
        >"$log" 2>&1
    rc=$?

    # ERROR diagnostics (including backend failures) fail the case;
    # WARNING diagnostics are allowed in DEFAULT mode and ignored here.
    errors=$(grep -E ': error:' "$log" || :)

    if [ "$rc" -eq 0 ] && [ -z "$errors" ]; then
        PASS=$((PASS + 1))
        continue
    fi

    FAIL=$((FAIL + 1))
    if [ -n "$errors" ]; then
        printf '%s\n' "$errors" | while IFS= read -r line; do
            printf '  ERROR %s\n' "$line"
        done
    else
        printf '  ERROR %s:1: compiler exited %s without a diagnostic\n' \
            "$src" "$rc"
    fi
done

printf 'FP_CORPUS_A %s %s %s\n' "$CASES" "$PASS" "$FAIL"
[ "$FAIL" -eq 0 ]
