#!/bin/sh
# Focused regression for issue #238: a parenthesised or conditional return
# expression must not drop the owner it transfers, and a forward goto must
# still be rejected by STRICT when it crosses a brace boundary to skip an
# owner declaration.
#
# Usage: CPLUS_BIN=/path/to/c+ sh tests/compiler/agent1/regression_issue238.sh
set -u
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/../../.." && pwd)
BUILD=${CPLUS_BUILD:-$ROOT/build}
CPLUS=${CPLUS_BIN:-$BUILD/c+}
WORK=${TMPDIR:-/tmp}/cplus-issue238-$$
mkdir -p "$WORK" || exit 1
trap 'rm -rf "$WORK"' EXIT INT TERM
fail() { echo "FAIL: $*" >&2; exit 1; }

POS="$ROOT/tests/cases/issue238_return_expression.cp"
GOTO="$ROOT/tests/compiler/agent1/issue238_goto.cp"
ENV="env -u SDKROOT -u CPLUS_CLANG PATH=/usr/bin:/bin:/usr/sbin:/sbin:/opt/homebrew/bin"

# Lowered C: the returned owner keeps its handle until the caller drops it.
# A read-through expression is not a transfer and must still be dropped.
$ENV "$CPLUS" "$POS" --strict --no-sanitize --no-werror \
    --emit-c "$WORK/lowered.c" -o "$WORK/probe.bin" >"$WORK/build.log" 2>&1 ||
    { cat "$WORK/build.log" >&2; fail "positive fixture did not build"; }
grep -Fq 'return (r);' "$WORK/lowered.c" ||
    fail "parenthesised return was rewritten with a pre-return drop"
grep -Fq 'return (c ? r1 : r2);' "$WORK/lowered.c" ||
    fail "conditional return was rewritten with pre-return drops"
grep -Fq '__cplus_ret = (r . id == 13); Res_drop(&r);' "$WORK/lowered.c" ||
    fail "read-through owner lost its scope-exit drop"

got=$("$WORK/probe.bin")
want=$(cat "$ROOT/tests/cases/issue238_return_expression.expected")
[ "$got" = "$want" ] ||
    fail "runtime drop order: got $(printf '%s' "$got" | tr '\n' ' ')"

# STRICT must report the specific diagnostic for a goto that leaves its block
# and skips an owner declared in the enclosing scope.
if $ENV "$CPLUS" -fsyntax-only --strict --no-werror "$GOTO" >"$WORK/goto.log" 2>&1; then
  cat "$WORK/goto.log" >&2
  fail "goto fixture was accepted by STRICT"
fi
grep -Fq "'goto' jumps over the declaration of a C+ owner" "$WORK/goto.log" ||
    fail "goto diagnostic missing; see $WORK/goto.log"

echo "issue #238 return expression / forward goto regression: PASS"
