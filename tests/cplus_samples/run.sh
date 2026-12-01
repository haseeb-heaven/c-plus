#!/bin/sh
# Deterministic gate for the Goose-inspired C+ sample ports.
#
# Builds every examples/cplus_samples/*.cp with the SAFE DEFAULT policy and
# with sanitizers OFF (the samples are checked by C+ analysis, not by UBSan),
# runs each sample twice, and verifies:
#   * build succeeded with no diagnostics,
#   * both runs exited 0 and wrote nothing to stderr,
#   * the two stdout streams are byte-identical (determinism), and
#   * stdout matches the committed golden file (no silent output drift).
#
# No Python. Set CPLUS to override the compiler (default: build-alpha/c+).
# Prints: CPLUS_SAMPLES <cases> <pass> <fail>. Exit 0 iff all cases pass.
set -u
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
SRC="$ROOT/examples/cplus_samples"
EXP="$ROOT/tests/cplus_samples/expected"
OUT="$ROOT/tests/cplus_samples/out"
if [ -n "${CPLUS:-}" ]; then
    :
elif [ -n "${CPLUS_BIN:-}" ]; then
    CPLUS=$CPLUS_BIN
elif [ -x "$ROOT/build/c+" ]; then
    CPLUS="$ROOT/build/c+"
else
    CPLUS="$ROOT/build-alpha/c+"
fi

if [ ! -x "$CPLUS" ]; then
    echo "CPLUS_SAMPLES compiler missing: $CPLUS"
    exit 2
fi
mkdir -p "$OUT" || exit 2
pass=0; fail=0; cases=0

for src in "$SRC"/*.cp; do
    [ -f "$src" ] || continue
    name=$(basename "$src" .cp)
    cases=$((cases + 1))
    build_log="$OUT/$name.build.log"
    if ! timeout 180 "$CPLUS" build "$src" --default --sanitize=none \
            -I"$ROOT" -o "$OUT/$name" >"$build_log" 2>&1; then
        echo "CPLUS_SAMPLES FAIL build $name"; tail -5 "$build_log"
        fail=$((fail + 1)); continue
    fi
    if ! timeout 120 "$OUT/$name" >"$OUT/$name.1.txt" 2>"$OUT/$name.1.err"; then
        echo "CPLUS_SAMPLES FAIL run1 $name"; tail -5 "$OUT/$name.1.err"
        fail=$((fail + 1)); continue
    fi
    if ! timeout 120 "$OUT/$name" >"$OUT/$name.2.txt" 2>"$OUT/$name.2.err"; then
        echo "CPLUS_SAMPLES FAIL run2 $name"; tail -5 "$OUT/$name.2.err"
        fail=$((fail + 1)); continue
    fi
    if [ -s "$OUT/$name.1.err" ] || [ -s "$OUT/$name.2.err" ]; then
        echo "CPLUS_SAMPLES FAIL stderr $name"; fail=$((fail + 1)); continue
    fi
    if ! cmp -s "$OUT/$name.1.txt" "$OUT/$name.2.txt"; then
        echo "CPLUS_SAMPLES FAIL nondeterministic $name"; fail=$((fail + 1)); continue
    fi
    if [ ! -f "$EXP/$name.txt" ]; then
        echo "CPLUS_SAMPLES FAIL no-golden $name"; fail=$((fail + 1)); continue
    fi
    if ! cmp -s "$EXP/$name.txt" "$OUT/$name.1.txt"; then
        echo "CPLUS_SAMPLES FAIL golden $name"
        diff -u "$EXP/$name.txt" "$OUT/$name.1.txt" | head -12
        fail=$((fail + 1)); continue
    fi
    pass=$((pass + 1))
done

echo "CPLUS_SAMPLES $cases $pass $fail"
[ "$fail" -eq 0 ]
