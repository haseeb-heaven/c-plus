#!/bin/sh
# C+ syntax examples gate: build and run each snippet, compare exact stdout.
# Prints: CPLUS_SYNTAX <cases> <pass> <fail>. POSIX sh only; no Python.
set -u
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
cd "$ROOT" || exit 2
export PATH=/usr/bin:/bin:/usr/sbin:/sbin:/opt/homebrew/bin
unset SDKROOT
unset CPLUS_CLANG

CPLUS=${CPLUS_BIN:-}
if [ -z "$CPLUS" ]; then
    # build/c+ is the documented layout (README, CI, SDK install);
    # build-alpha/c+ remains only as a legacy fallback.
    if [ -x "$ROOT/build/c+" ]; then
        CPLUS="$ROOT/build/c+"
    elif [ -x "$ROOT/build-alpha/c+" ]; then
        CPLUS="$ROOT/build-alpha/c+"
    elif command -v c+ >/dev/null 2>&1; then
        CPLUS=$(command -v c+)
    else
        echo "CPLUS_SYNTAX 0 0 1"
        echo "c+ compiler not found" >&2
        exit 2
    fi
fi

D=examples/cplus_syntax
E=tests/cplus_syntax/expected
BIN=/tmp/syn
OUT=/tmp/cplus_syntax.out
ERR=/tmp/cplus_syntax.err
LOG=/tmp/cplus_syntax.build.log
pass=0; fail=0; cases=0

for n in 001_Loops 002_PrintScan 003_Managed 004_Classes 005_Datastack; do
    cases=$((cases + 1))
    src="$D/C+_$n.cp"
    exp="$E/C+_$n.out"
    if [ ! -f "$src" ] || [ ! -f "$exp" ]; then
        echo "CPLUS_SYNTAX FAIL missing $n" >&2
        fail=$((fail + 1))
        continue
    fi
    if ! "$CPLUS" "$src" --default --sanitize=none -o "$BIN" >"$LOG" 2>&1; then
        echo "CPLUS_SYNTAX FAIL build $n" >&2
        tail -5 "$LOG" >&2
        fail=$((fail + 1))
        continue
    fi
    if [ "$n" = "002_PrintScan" ]; then
        printf 'demo\n' | "$BIN" >"$OUT" 2>"$ERR"
        rc=$?
    else
        "$BIN" >"$OUT" 2>"$ERR"
        rc=$?
    fi
    if [ "$rc" -ne 0 ] || ! cmp -s "$OUT" "$exp" || [ -s "$ERR" ]; then
        echo "CPLUS_SYNTAX FAIL run $n" >&2
        echo "--- expected ---" >&2; cat "$exp" >&2
        echo "--- actual ---" >&2; cat "$OUT" >&2
        echo "--- stderr ---" >&2; cat "$ERR" >&2
        fail=$((fail + 1))
        continue
    fi
    pass=$((pass + 1))
done

echo "CPLUS_SYNTAX $cases $pass $fail"
[ "$fail" -eq 0 ]
