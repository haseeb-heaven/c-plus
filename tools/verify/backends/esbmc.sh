#!/bin/sh
# ESBMC backend adapter for `c+ verify` (issue #285).
#
# Runs ESBMC's bounded model checker over a lowered program and prints exactly
# one single-line JSON status object on stdout.  All backend output goes to
# stderr/temp files, never stdout.
#
# Usage: sh esbmc.sh --lowered <file.c> [--model <file.c>] [--mode safe|legacy]
#                    [--unwind <n>] [--timeout <s>] [--runtime]
#
# Statuses: BOUNDED_PASS (no violation at the bound; never a proof), FAIL
# (counterexample), UNKNOWN (time limit, or the bound cut a loop short),
# UNSUPPORTED (unmodelled C+ runtime entry point, or --runtime requested),
# ERROR (infrastructure).  Exit 0 after printing a status, 3 when ESBMC is
# missing, 2 on usage errors.

set -u

LOWERED=""
MODEL=""
UNWIND=${VERIFY_UNWIND:-12}
LIMIT=${VERIFY_TIMEOUT:-120}
RUNTIME=0

need_value() {
    [ $# -ge 2 ] && [ -n "$2" ] || { echo "error: option $1 requires a value" >&2; exit 2; }
}

while [ $# -gt 0 ]; do
    case $1 in
        --lowered) need_value "$@"; LOWERED=$2; shift 2 ;;
        --model) need_value "$@"; MODEL=$2; shift 2 ;;
        --mode) need_value "$@"; shift 2 ;;
        --unwind) need_value "$@"; UNWIND=$2; shift 2 ;;
        --timeout) need_value "$@"; LIMIT=$2; shift 2 ;;
        --runtime) RUNTIME=1; shift ;;
        *) echo "error: unknown option $1" >&2; exit 2 ;;
    esac
done
[ -n "$LOWERED" ] || { echo "error: --lowered is required" >&2; exit 2; }
[ -f "$LOWERED" ] || { echo "error: $LOWERED not found" >&2; exit 2; }

json_escape() {
    printf '%s' "$1" | sed -e 's/\\/\\\\/g' -e 's/"/\\"/g' | tr '\n' ' '
}

emit() {
    printf '{"backend":"esbmc","version":"%s","status":"%s","properties":"%s","detail":"%s"}\n' \
        "$(json_escape "$1")" "$2" "$(json_escape "$3")" "$(json_escape "$4")"
    exit 0
}

ESBMC=${ESBMC_BIN:-}
if [ -z "$ESBMC" ]; then
    ESBMC=$(command -v esbmc 2>/dev/null || true)
fi
if [ -z "$ESBMC" ] || [ ! -x "$ESBMC" ]; then
    echo "error: esbmc not found (set ESBMC_BIN or install ESBMC)" >&2
    exit 3
fi
VERSION=$("$ESBMC" --version 2>&1 | head -1)
[ -n "$VERSION" ] || { echo "error: esbmc did not report a version" >&2; exit 3; }

if [ "$RUNTIME" = "1" ]; then
    emit "$VERSION" UNSUPPORTED "-" \
        "ESBMC is a bounded model checker and has no runtime-instrumentation (E-ACSL) mode"
fi

LOG=$(mktemp "${TMPDIR:-/tmp}/cplus-esbmc.XXXXXX") || exit 2
trap 'rm -f "$LOG"' EXIT INT TERM

# Bounded execution without GNU timeout, which macOS does not ship.
if command -v timeout >/dev/null 2>&1; then
    timeout "$LIMIT" "$ESBMC" --unwind "$UNWIND" --force-malloc-success \
        --overflow-check ${MODEL:+"$MODEL"} "$LOWERED" >"$LOG" 2>&1
    rc=$?
else
    "$ESBMC" --unwind "$UNWIND" --force-malloc-success --overflow-check \
        ${MODEL:+"$MODEL"} "$LOWERED" >"$LOG" 2>&1 &
    _pid=$!
    _n=0
    while [ "$_n" -lt "$LIMIT" ] && kill -0 "$_pid" 2>/dev/null; do
        sleep 1
        _n=$((_n + 1))
    done
    if kill -0 "$_pid" 2>/dev/null; then
        kill -9 "$_pid" 2>/dev/null
        rc=124
    else
        wait "$_pid"
        rc=$?
    fi
fi

PROPS=$(grep -oE '^\*\* [0-9]+ of [0-9]+ properties failed' "$LOG" |
        awk '{print $2 "/" $4}' | head -1)
[ -n "${PROPS:-}" ] || PROPS="-"

if [ "$rc" -eq 124 ]; then
    emit "$VERSION" UNKNOWN "$PROPS" "time limit of ${LIMIT}s reached"
fi
if [ "$rc" -ge 125 ] && [ "$rc" -le 127 ]; then
    emit "$VERSION" ERROR "$PROPS" "timeout could not start ESBMC (exit $rc)"
fi
if grep -q 'no body for function' "$LOG" 2>/dev/null; then
    _names=$(grep -o 'no body for function [A-Za-z_0-9]*' "$LOG" |
             awk '{print $5}' | sort -u | tr '\n' ' ')
    emit "$VERSION" UNSUPPORTED "$PROPS" "unmodelled runtime entry point(s): $_names"
fi
if grep -q 'VERIFICATION SUCCESSFUL' "$LOG" 2>/dev/null; then
    emit "$VERSION" BOUNDED_PASS "$PROPS" "no violation at unwind $UNWIND (not a proof)"
fi
if grep -q 'VERIFICATION FAILED' "$LOG" 2>/dev/null; then
    _failed=$(grep -E '^  FAILED' "$LOG" 2>/dev/null | sed 's/^  FAILED  *//')
    if [ -n "$_failed" ] &&
       [ -z "$(printf '%s\n' "$_failed" | grep -v 'unwinding assertion')" ]; then
        emit "$VERSION" UNKNOWN "$PROPS" \
            "bound of $UNWIND cut a loop short; verdict inconclusive"
    fi
    _first=$(printf '%s\n' "$_failed" | head -1)
    [ -n "$_first" ] || _first="counterexample"
    emit "$VERSION" FAIL "$PROPS" "$_first"
fi
if grep -qE '^(ERROR|error:)|PARSING ERROR' "$LOG" 2>/dev/null; then
    _err=$(grep -E '^(ERROR|error:)|PARSING ERROR' "$LOG" | head -1)
    emit "$VERSION" ERROR "$PROPS" "$_err"
fi
emit "$VERSION" ERROR "$PROPS" "no verdict line in ESBMC output (exit $rc)"
