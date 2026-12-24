#!/bin/sh
# C+ specification conformance suite.
#
# Usage: tests/spec_conformance/run_spec_conformance.sh [section-prefix]
#
# Layout: one directory per specification section.
#   sections/<NN-name>/pass/<case>.c|.cp        must compile (and run if runnable)
#                                              optional <case>.expected, <case>.stdin
#   sections/<NN-name>/fail/<case>.c|.cp        must be rejected
#                             <case>.err        required: expected diagnostic text
#   sections/<NN-name>/unsupported/<case>.c|.cp not implemented per the spec
#                             <case>.unsupported required: "status=<state>" where
#                             state is accepted|rejected|diagnosed, plus any note
#
# Verdicts are PASS, FAIL, UNSUPPORTED and ERROR (infrastructure). UNSUPPORTED
# is never counted as a pass and never dropped: the runner checks that the
# recorded behaviour still holds, so a silent change is visible.
#
# Exit status: 0 when no case FAILed, 1 otherwise, 2 on infrastructure error.

set -u

ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
CPLUS=${CPLUS_BIN:-"$ROOT/build/c+"}
OUT="$ROOT/tests/spec_conformance/out"
PATTERN=${1:-}

TOTAL_PASS=0
TOTAL_FAIL=0
TOTAL_UNSUP=0
TOTAL_ERR=0
SECTIONS=0
FAILED=""
BROKEN=""

if [ ! -x "$CPLUS" ]; then
  echo "error: C+ compiler not found at $CPLUS (build with cmake --build build --target c+)" >&2
  exit 2
fi

mkdir -p "$OUT"

# The runner writes one build tree and one executable per case into $OUT, so two
# concurrent runs would overwrite each other's binaries and report phantom
# failures. Take a lock instead of racing: an atomic mkdir is portable to sh.
LOCK="$OUT/.lock"
if ! mkdir "$LOCK" 2>/dev/null; then
  holder=$(cat "$LOCK/pid" 2>/dev/null || echo unknown)
  echo "error: another conformance run is using $OUT (pid $holder); remove $LOCK if it is stale" >&2
  exit 2
fi
echo $$ >"$LOCK/pid"
trap 'rm -rf "$LOCK"' EXIT INT TERM

pass_case() {
  TOTAL_PASS=$((TOTAL_PASS + 1))
  printf '    pass  %s\n' "$1"
}

fail_case() {
  TOTAL_FAIL=$((TOTAL_FAIL + 1))
  FAILED="$FAILED
  - $1: $2"
  printf '    FAIL  %s (%s)\n' "$1" "$2"
}

# Infrastructure problems are distinct from a failing case: they mean the suite
# itself could not be trusted, not that the compiler disagreed with the spec.
error_case() {
  TOTAL_ERR=$((TOTAL_ERR + 1))
  BROKEN="$BROKEN
  - $1: $2"
  printf '    ERR   %s (%s)\n' "$1" "$2"
}

unsup_case() {
  TOTAL_UNSUP=$((TOTAL_UNSUP + 1))
  printf '    unsup %s [%s]\n' "$1" "$2"
}

# Normalise a case's combined compiler output so `.err` files can be short
# substrings that survive clang's source-line quoting.
check_output() {
  cat "$1" 2>/dev/null
}

# A case may carry a sibling `<name>.args` file with extra compiler arguments
# (for example `--strict`), so a mode-dependent rule is tested in the mode the
# specification names instead of whatever the default mode happens to do.
case_args() {
  if [ -f "$1" ]; then
    sed -e 's/#.*$//' "$1"
  fi
}

run_pass() {
  local src="$1" name="$2" exe log extra
  exe="$OUT/$name.bin"
  log="$OUT/$name.build.log"
  extra=$(case_args "${src%.*}.args")
  if ! "$CPLUS" $extra "$src" -o "$exe" >"$log" 2>&1; then
    fail_case "$name" "expected compilation to succeed; see tests/spec_conformance/out/$(basename "$log")"
    return
  fi
  stdin="/dev/null"
  [ -f "${src%.*}.stdin" ] && stdin="${src%.*}.stdin"
  "$exe" <"$stdin" >"$OUT/$name.stdout" 2>"$OUT/$name.stderr"
  rc=$?
  if [ "$rc" -ne 0 ]; then
    fail_case "$name" "exited with $rc; stderr: $(head -1 "$OUT/$name.stderr")"
    return
  fi
  if [ -f "${src%.*}.expected" ]; then
    if ! diff -u "${src%.*}.expected" "$OUT/$name.stdout" >"$OUT/$name.diff" 2>&1; then
      fail_case "$name" "stdout mismatch; see tests/spec_conformance/out/$name.diff"
      return
    fi
  fi
  pass_case "$name"
}

run_fail() {
  local src="$1" name="$2" want log extra
  log="$OUT/$name.check.log"
  extra=$(case_args "${src%.*}.args")
  if [ ! -f "${src%.*}.err" ]; then
    error_case "$name" "missing $(basename "${src%.*}").err (a must-fail case owes its expected diagnostic)"
    return
  fi
  want=$(head -1 "${src%.*}.err")
  if "$CPLUS" -fsyntax-only $extra "$src" >"$log" 2>&1; then
    fail_case "$name" "expected rejection, but the compiler accepted it"
    return
  fi
  if ! grep -qF -- "$want" "$log"; then
    fail_case "$name" "expected diagnostic '$want' not found; see tests/spec_conformance/out/$name.check.log"
    return
  fi
  pass_case "$name"
}

run_unsupported() {
  local src="$1" name="$2" rec got log
  if [ ! -f "${src%.*}.unsupported" ]; then
    error_case "$name" "missing $(basename "${src%.*}").unsupported (an unsupported case owes its recorded behaviour)"
    return
  fi
  rec=$(sed -n 's/^status=\([a-z]*\).*/\1/p' "${src%.*}.unsupported" | head -1)
  note=$(sed -n 's/^issue=\(.*\)/\1/p' "${src%.*}.unsupported" | head -1)
  log="$OUT/$name.unsupported.log"
  if "$CPLUS" -fsyntax-only --no-werror "$src" >"$log" 2>&1; then
    got=accepted
  else
    got=rejected
  fi
  [ "$got" = "diagnosed" ] && got=rejected
  if [ -z "$rec" ]; then
    error_case "$name" "cannot parse status= from $(basename "${src%.*}").unsupported"
    return
  fi
  if [ "$rec" != "$got" ] && ! { [ "$rec" = "diagnosed" ] && [ "$got" = "rejected" ]; }; then
    fail_case "$name" "recorded behaviour '$rec' no longer matches '$got'; update the record and the spec"
    return
  fi
  unsup_case "$name" "${note:-recorded: $rec}"
}

# A runtime-trap case must compile (with --no-werror) and then fail when run:
# the specification says a checked violation is a trap, not a compile error.
run_runtrap() {
  local src="$1" name="$2" want exe log rc
  log="$OUT/$name.build.log"
  exe="$OUT/$name.bin"
  want=$(head -1 "${src%.*}.stderr")
  expect=$(head -1 "${src%.*}.exit" 2>/dev/null)
  [ -n "$expect" ] || expect=134
  if ! "$CPLUS" --no-werror "$src" -o "$exe" >"$log" 2>&1; then
    fail_case "$name" "expected the program to build and trap at run time; see tests/spec_conformance/out/$name.build.log"
    return
  fi
  "$exe" >"$OUT/$name.stdout" 2>"$OUT/$name.stderr"
  rc=$?
  if [ "$rc" -eq 0 ]; then
    fail_case "$name" "expected the checked violation to terminate the program, but it exited 0"
    return
  fi
  if [ "$rc" -ne "$expect" ]; then
    fail_case "$name" "expected exit $expect, got $rc; see tests/spec_conformance/out/$name.stderr"
    return
  fi
  if ! grep -qF -- "$want" "$OUT/$name.stderr"; then
    fail_case "$name" "expected stderr '$want'; see tests/spec_conformance/out/$name.stderr"
    return
  fi
  pass_case "$name"
}

for secdir in "$ROOT"/tests/spec_conformance/sections/*/; do
  [ -d "$secdir" ] || continue
  section=$(basename "$secdir")
  case "$section" in
    *"$PATTERN"*) ;;
    *) continue ;;
  esac
  SECTIONS=$((SECTIONS + 1))
  sec_pass=0
  sec_fail=0
  sec_unsup=0
  before_pass=$TOTAL_PASS
  before_fail=$TOTAL_FAIL
  before_unsup=$TOTAL_UNSUP
  echo "== $section"
  for src in "$secdir"pass/*.c "$secdir"pass/*.cp; do
    [ -e "$src" ] || continue
    base=$(basename "$src"); base=${base%.c}; base=${base%.cp}
    run_pass "$src" "$section-$base"
  done
  for src in "$secdir"fail/*.c "$secdir"fail/*.cp; do
    [ -e "$src" ] || continue
    base=$(basename "$src"); base=${base%.c}; base=${base%.cp}
    run_fail "$src" "$section-$base"
  done
  for src in "$secdir"runtrap/*.c "$secdir"runtrap/*.cp; do
    [ -e "$src" ] || continue
    base=$(basename "$src"); base=${base%.c}; base=${base%.cp}
    run_runtrap "$src" "$section-$base"
  done
  for src in "$secdir"unsupported/*.c "$secdir"unsupported/*.cp; do
    [ -e "$src" ] || continue
    base=$(basename "$src"); base=${base%.c}; base=${base%.cp}
    run_unsupported "$src" "$section-$base"
  done
  sec_pass=$((TOTAL_PASS - before_pass))
  sec_fail=$((TOTAL_FAIL - before_fail))
  sec_unsup=$((TOTAL_UNSUP - before_unsup))
  if [ -f "$secdir/policy.md" ] && [ "$sec_pass" -eq 0 ] && [ "$sec_fail" -eq 0 ] && [ "$sec_unsup" -eq 0 ]; then
    printf '  %-30s POLICY (normative text only, no executable case)\n' "$section"
  else
    printf '  %-30s PASS %d  FAIL %d  UNSUPPORTED %d\n' "$section" "$sec_pass" "$sec_fail" "$sec_unsup"
  fi
done

echo
echo "SPEC CONFORMANCE: sections=$SECTIONS pass=$TOTAL_PASS fail=$TOTAL_FAIL unsupported=$TOTAL_UNSUP errors=$TOTAL_ERR"
if [ -n "$FAILED" ]; then
  printf 'failed cases:%s\n' "$FAILED"
fi
if [ -n "$BROKEN" ]; then
  printf 'harness errors:%s\n' "$BROKEN"
fi
if [ "$TOTAL_ERR" -gt 0 ]; then
  exit 2
fi
[ "$TOTAL_FAIL" -eq 0 ] || exit 1
exit 0
