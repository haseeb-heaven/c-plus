#!/bin/sh
# Tests for the `c+ verify` orchestrator (issue #285).
#
# These exercise the orchestrator's contract — status classification, JSON
# report shape and exit codes — with *stub* backends, so they run without
# ESBMC, Frama-C or any external verifier installed. A stub backend produces
# canned tool output; nothing here is evidence about C+ safety or about a real
# verifier. Real backends are covered by run_esbmc.sh / run_frama_c.sh.
#
# Usage: CPLUS_BIN="$PWD/build/c+" sh tests/verification/verify_cli_test.sh
# Exit codes: 0 all checks pass, 1 a check failed.

set -u

ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
CPLUS=${CPLUS_BIN:-"$ROOT/build/c+"}
VERIFY="$ROOT/tools/verify/cplus-verify.sh"
CASE="$ROOT/tests/verification/cases/arrays_safe.cp"
TMP=$(mktemp -d "${TMPDIR:-/tmp}/cplus-verify-test.XXXXXX") || exit 1
trap 'rm -rf "$TMP"' EXIT INT TERM

if [ ! -x "$CPLUS" ]; then
    echo "error: C+ compiler not found at $CPLUS" >&2
    exit 1
fi
if [ ! -x "$ROOT/build/c+" ] && [ ! -x "$CPLUS" ]; then
    exit 1
fi

PASS=0
FAIL=0
ok() { PASS=$((PASS + 1)); printf '  ok   %s\n' "$1"; }
bad() { FAIL=$((FAIL + 1)); printf '  FAIL %s: %s\n' "$1" "$2"; }

# A stub backend: `--version` reports a version, any analysis prints $BODY and
# exits $RC.
make_stub() {
    _path=$1
    _body=$2
    _rc=${3:-0}
    cat > "$_path" <<EOF
#!/bin/sh
if [ "\${1:-}" = "--version" ]; then echo "ESBMC version 0.0-stub"; exit 0; fi
if [ "\${1:-}" = "-version" ]; then echo "stub 0.0"; exit 0; fi
cat <<'BODY'
$_body
BODY
exit $_rc
EOF
    chmod +x "$_path"
}

# run_case <label> <expected-exit> <expected-status> <stub-body> [extra args...]
run_case() {
    _label=$1; _want_rc=$2; _want_status=$3; _body=$4
    shift 4
    make_stub "$TMP/esbmc" "$_body" 0
    ESBMC_BIN="$TMP/esbmc" FRAMAC_BIN="$TMP/no-frama-c" \
        sh "$VERIFY" --cplus "$CPLUS" --backend esbmc --report json "$@" "$CASE" \
        >"$TMP/out.json" 2>"$TMP/err.log"
    _rc=$?
    if [ "$_rc" -ne "$_want_rc" ]; then
        bad "$_label" "exit $_rc, expected $_want_rc ($(tail -1 "$TMP/err.log"))"
        return
    fi
    if ! grep -q "\"status\":\"$_want_status\"" "$TMP/out.json"; then
        bad "$_label" "report status is not $_want_status"
        return
    fi
    ok "$_label"
}

run_case "bounded pass maps to BOUNDED_PASS/0" 0 BOUNDED_PASS "VERIFICATION SUCCESSFUL"
run_case "counterexample maps to FAIL/1" 1 FAIL "VERIFICATION FAILED
  FAILED assertion index < length"
run_case "unwinding assertion maps to UNKNOWN/5" 5 UNKNOWN "VERIFICATION FAILED
  FAILED unwinding assertion loop 0"
run_case "unmodelled runtime entry maps to UNSUPPORTED/5" 5 UNSUPPORTED "ERROR: no body for function __cplus_missing"
run_case "tool error maps to ERROR/4" 4 ERROR "ERROR: could not parse input"
run_case "--runtime asks for E-ACSL, ESBMC reports UNSUPPORTED/5" 5 UNSUPPORTED "VERIFICATION SUCCESSFUL" --runtime

# No backend installed at all: honest exit 3, never success.
ESBMC_BIN="$TMP/missing-esbmc" FRAMAC_BIN="$TMP/missing-frama-c" \
    sh "$VERIFY" --cplus "$CPLUS" --backend all --report json "$CASE" \
    >"$TMP/out.json" 2>"$TMP/err.log"
rc=$?
if [ "$rc" -eq 3 ] && grep -q '"status":"UNAVAILABLE"' "$TMP/out.json" &&
   grep -q '"lowered":false' "$TMP/out.json"; then
    ok "no backend installed reports UNAVAILABLE/3"
else
    bad "no backend installed reports UNAVAILABLE/3" "exit $rc"
fi

# A missing backend named explicitly must not be reported as a pass.
ESBMC_BIN="$TMP/missing-esbmc" sh "$VERIFY" --cplus "$CPLUS" --backend esbmc "$CASE" \
    >"$TMP/out.log" 2>&1
rc=$?
if [ "$rc" -eq 3 ]; then
    ok "explicit missing backend exits 3"
else
    bad "explicit missing backend exits 3" "exit $rc"
fi

# --require with one backend present and one missing exits 3.
make_stub "$TMP/esbmc" "VERIFICATION SUCCESSFUL" 0
ESBMC_BIN="$TMP/esbmc" FRAMAC_BIN="$TMP/missing-frama-c" \
    sh "$VERIFY" --cplus "$CPLUS" --backend all --require "$CASE" >"$TMP/out.log" 2>&1
rc=$?
if [ "$rc" -eq 3 ]; then
    ok "--require fails when a requested backend is missing"
else
    bad "--require fails when a requested backend is missing" "exit $rc"
fi

# Without --require, one missing backend does not fail a passing run.
ESBMC_BIN="$TMP/esbmc" FRAMAC_BIN="$TMP/missing-frama-c" \
    sh "$VERIFY" --cplus "$CPLUS" --backend all --report json "$CASE" \
    >"$TMP/out.json" 2>"$TMP/err.log"
rc=$?
if [ "$rc" -eq 0 ] && grep -q '"backend":"frama-c","available":false' "$TMP/out.json"; then
    ok "missing unrequested backend is reported, not fatal"
else
    bad "missing unrequested backend is reported, not fatal" "exit $rc"
fi

# A rejected C+ input is REJECTED/2, not a backend verdict.
REJECT="$ROOT/tests/compile_fail/alloc_size_oob.c"
if [ -f "$REJECT" ]; then
    make_stub "$TMP/esbmc" "VERIFICATION SUCCESSFUL" 0
    ESBMC_BIN="$TMP/esbmc" sh "$VERIFY" --cplus "$CPLUS" --backend esbmc --report json \
        "$REJECT" >"$TMP/out.json" 2>"$TMP/err.log"
    rc=$?
    if [ "$rc" -eq 2 ] && grep -q '"status":"REJECTED"' "$TMP/out.json"; then
        ok "c+ rejection maps to REJECTED/2"
    else
        bad "c+ rejection maps to REJECTED/2" "exit $rc"
    fi

    # A rejected input still reports an unavailable backend as unavailable.
    ESBMC_BIN="$TMP/esbmc" FRAMAC_BIN="$TMP/missing-frama-c" \
        sh "$VERIFY" --cplus "$CPLUS" --backend all --report json \
        "$REJECT" >"$TMP/out.json" 2>"$TMP/err.log"
    rc=$?
    if [ "$rc" -eq 2 ] && grep -q '"backend":"frama-c","available":false,"version":"","status":"UNAVAILABLE"' "$TMP/out.json"; then
        ok "rejected input keeps missing backend unavailable"
    else
        bad "rejected input keeps missing backend unavailable" "exit $rc"
    fi
fi

# A value-taking option with no value is a usage error, not a hang.
sh "$VERIFY" --backend >"$TMP/out.log" 2>&1
rc=$?
if [ "$rc" -eq 2 ] && grep -q "option --backend requires a value" "$TMP/out.log"; then
    ok "missing option value is a usage error"
else
    bad "missing option value is a usage error" "exit $rc"
fi

# A timeout invocation error is an infrastructure ERROR, not a time limit.
make_stub "$TMP/esbmc-125" "" 125
_out=$(ESBMC_BIN="$TMP/esbmc-125" sh "$ROOT/tools/verify/backends/esbmc.sh" --lowered "$CASE" 2>&1)
case "$_out" in
    *'"status":"ERROR"'*) ok "timeout invocation failure is ERROR" ;;
    *) bad "timeout invocation failure is ERROR" "$_out" ;;
esac

# Frama-C adapter contract with stub tools: Eva's zero-alarm summary is PASS,
# an alarm is FAIL, an unmodelled C+ runtime entry is UNSUPPORTED, and
# --runtime (E-ACSL) reports UNSUPPORTED instead of claiming a pass.
make_stub "$TMP/frama-c" "[eva] ====== VALUES COMPUTED ======
[eva:summary] ====== ANALYSIS SUMMARY ======
  0 alarms generated by the analysis." 0
_out=$(FRAMAC_BIN="$TMP/frama-c" sh "$ROOT/tools/verify/backends/frama-c.sh" \
    --lowered "$CASE" --model "$ROOT/tests/verification/model/cplus_runtime_model.c" 2>&1)
case "$_out" in
    *'"status":"PASS"'*) ok "frama-c zero alarms maps to PASS" ;;
    *) bad "frama-c zero alarms maps to PASS" "$_out" ;;
esac

make_stub "$TMP/frama-c" "[eva:summary] ====== ANALYSIS SUMMARY ======
  1 alarm generated by the analysis:
       1 invalid memory access
[eva:alarm] tests/verification/cases/arrays_oob.cp:12: Warning:
  out of bounds write. assert \\valid(p);" 0
_out=$(FRAMAC_BIN="$TMP/frama-c" sh "$ROOT/tools/verify/backends/frama-c.sh" \
    --lowered "$CASE" --model "$ROOT/tests/verification/model/cplus_runtime_model.c" 2>&1)
case "$_out" in
    *'"status":"FAIL"'*'arrays_oob.cp:12'*) ok "frama-c alarm maps to FAIL with source location" ;;
    *) bad "frama-c alarm maps to FAIL with source location" "$_out" ;;
esac

make_stub "$TMP/frama-c" "[kernel:annot:missing-spec] tests/verification/cases/pointer_arithmetic.cp:10: Warning:
  Neither code nor specification for function cplus_check_ptr_formation, generating default assigns from the prototype
[eva:summary] ====== ANALYSIS SUMMARY ======
  0 alarms generated by the analysis." 0
_out=$(FRAMAC_BIN="$TMP/frama-c" sh "$ROOT/tools/verify/backends/frama-c.sh" \
    --lowered "$CASE" --model "$ROOT/tests/verification/model/cplus_runtime_model.c" 2>&1)
case "$_out" in
    *'"status":"UNSUPPORTED"'*'cplus_check_ptr_formation'*) ok "frama-c unmodelled runtime entry maps to UNSUPPORTED" ;;
    *) bad "frama-c unmodelled runtime entry maps to UNSUPPORTED" "$_out" ;;
esac

make_stub "$TMP/frama-c" "[eva:summary] ====== ANALYSIS SUMMARY ======
  0 alarms generated by the analysis." 0
_out=$(FRAMAC_BIN="$TMP/frama-c" sh "$ROOT/tools/verify/backends/frama-c.sh" \
    --lowered "$CASE" --runtime 2>&1)
case "$_out" in
    *'"status":"UNSUPPORTED"'*'E-ACSL'*) ok "frama-c --runtime reports UNSUPPORTED (E-ACSL)" ;;
    *) bad "frama-c --runtime reports UNSUPPORTED (E-ACSL)" "$_out" ;;
esac

# Orchestrator integration: Frama-C PASS is exit 0 and a PASS status.
make_stub "$TMP/frama-c" "[eva:summary] ====== ANALYSIS SUMMARY ======
  0 alarms generated by the analysis." 0
FRAMAC_BIN="$TMP/frama-c" sh "$VERIFY" --cplus "$CPLUS" --backend frama-c \
    --report json "$CASE" >"$TMP/out.json" 2>"$TMP/err.log"
rc=$?
if [ "$rc" -eq 0 ] && grep -q '"backend":"frama-c"' "$TMP/out.json" &&
   grep -q '"status":"PASS"' "$TMP/out.json"; then
    ok "frama-c PASS through the orchestrator is exit 0"
else
    bad "frama-c PASS through the orchestrator is exit 0" "exit $rc"
fi

# `c+ verify --list` reports discovery without needing a source.
ESBMC_BIN="$TMP/esbmc" FRAMAC_BIN="$TMP/missing-frama-c" \
    sh "$VERIFY" --cplus "$CPLUS" --list >"$TMP/out.log" 2>&1
rc=$?
if [ "$rc" -eq 0 ] && grep -q "esbmc  available" "$TMP/out.log" &&
   grep -q "frama-c  unavailable" "$TMP/out.log"; then
    ok "--list reports discovery"
else
    bad "--list reports discovery" "exit $rc"
fi

printf 'verify_cli_test: %s passed, %s failed\n' "$PASS" "$FAIL"
[ "$FAIL" -eq 0 ]
