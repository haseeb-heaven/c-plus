#!/bin/sh
# Frama-C backend adapter for `c+ verify` (issue #383).
#
# Runs Frama-C's Eva value analysis over the lowered program plus the C+
# runtime verification model and prints exactly one single-line JSON status
# object on stdout.  All backend output goes to stderr/temp files, never
# stdout.
#
# Usage: sh frama-c.sh --lowered <file.c> [--model <file.c>] [--mode safe|legacy]
#                      [--unwind <n>] [--timeout <s>] [--runtime]
#
# Statuses: PASS (Eva finished with no alarm), FAIL (Eva raised at least one
# alarm: a possible runtime error, not a counterexample), UNKNOWN (time limit),
# UNSUPPORTED (Frama-C cannot parse the lowered C, a reachable C+ runtime
# entry point has no model, or --runtime asked for E-ACSL), ERROR
# (infrastructure).  Exit 0 after printing a status, 3 when Frama-C is missing,
# 2 on usage errors.
#
# WP is not invoked: C+ has no ACSL contract syntax and the lowered C carries
# no contracts, so there is no contract translation to prove.
#
# --runtime (E-ACSL) is reported UNSUPPORTED: the pinned Ubuntu 24.04
# frama-c-base package ships no e-acsl-gcc.sh runtime driver, and C+ has no
# source-level annotation mapping to instrument.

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
    printf '{"backend":"frama-c","version":"%s","status":"%s","properties":"%s","detail":"%s"}\n' \
        "$(json_escape "$1")" "$2" "$(json_escape "$3")" "$(json_escape "$4")"
    exit 0
}

FRAMAC=${FRAMAC_BIN:-}
if [ -z "$FRAMAC" ]; then
    FRAMAC=$(command -v frama-c 2>/dev/null || true)
fi
if [ -z "$FRAMAC" ] || [ ! -x "$FRAMAC" ]; then
    echo "error: frama-c not found (set FRAMAC_BIN or install Frama-C)" >&2
    exit 3
fi
VERSION=$("$FRAMAC" -version 2>&1 | head -1)
[ -n "$VERSION" ] || { echo "error: frama-c did not report a version" >&2; exit 3; }

if [ "$RUNTIME" = "1" ]; then
    emit "$VERSION" UNSUPPORTED "-" \
        "E-ACSL runtime instrumentation is not implemented: the pinned frama-c-base package has no e-acsl-gcc.sh runtime driver and C+ has no source-level annotation mapping"
fi

LOG=$(mktemp "${TMPDIR:-/tmp}/cplus-framac.XXXXXX") || exit 2
trap 'rm -f "$LOG"' EXIT INT TERM

# Bounded execution without GNU timeout, which macOS does not ship.
if command -v timeout >/dev/null 2>&1; then
    timeout "$LIMIT" "$FRAMAC" -eva -eva-precision 4 \
        -eva-no-alloc-returns-null -main main \
        "$LOWERED" ${MODEL:+"$MODEL"} >"$LOG" 2>&1
    rc=$?
else
    "$FRAMAC" -eva -eva-precision 4 -eva-no-alloc-returns-null -main main \
        "$LOWERED" ${MODEL:+"$MODEL"} >"$LOG" 2>&1 &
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

if [ "$rc" -eq 124 ]; then
    emit "$VERSION" UNKNOWN "-" "time limit of ${LIMIT}s reached"
fi
if [ "$rc" -ge 125 ] && [ "$rc" -le 127 ]; then
    emit "$VERSION" ERROR "-" "timeout could not start Frama-C (exit $rc)"
fi

if grep -q 'Frama-C aborted' "$LOG" 2>/dev/null; then
    _err=$(grep -E 'syntax error|Error|error:' "$LOG" | head -1 | sed 's/^[[:space:]]*//')
    [ -n "$_err" ] || _err="invalid user input"
    if grep -q 'invalid user input' "$LOG" 2>/dev/null; then
        emit "$VERSION" UNSUPPORTED "-" "Frama-C could not parse the lowered C: $_err"
    fi
    emit "$VERSION" ERROR "-" "Frama-C aborted: $_err"
fi

UNMODELLED=$(grep -oE 'Neither code nor specification for function _*cplus_[A-Za-z0-9_]+' \
        "$LOG" 2>/dev/null | sed 's/.*function //' | sort -u | tr '\n' ' ')
if [ -n "$UNMODELLED" ]; then
    emit "$VERSION" UNSUPPORTED "-" \
        "unmodelled C+ runtime entry point(s): $UNMODELLED"
fi

alarm_first() {
    awk '
        /^\[eva:alarm\]/ {
            loc = $0
            sub(/^\[eva:alarm\] /, "", loc)
            sub(/: Warning:.*/, "", loc)
            msg = ""
            if ((getline line) > 0) {
                msg = line
                gsub(/^[ \t]+/, "", msg)
            }
            printf "%s: %s", loc, msg
            exit
        }' "$LOG"
}

SUMMARY_ALARMS=$(grep -E '^[[:space:]]*[0-9]+ alarms? generated by the analysis' "$LOG" 2>/dev/null |
                 head -1 | awk '{print $1}')
ALARM_LINES=$(grep -c '^\[eva:alarm\]' "$LOG" 2>/dev/null | tr -d ' ')

# An Eva alarm is reported even when the summary counter says 0 (for example a
# precondition alarm inside a model assertion), so alarm lines take precedence.
_HAS_ALARM=0
if [ -n "$SUMMARY_ALARMS" ] && [ "$SUMMARY_ALARMS" -gt 0 ]; then _HAS_ALARM=1; fi
if [ -n "${ALARM_LINES:-}" ] && [ "$ALARM_LINES" -gt 0 ]; then _HAS_ALARM=1; fi
if [ "$_HAS_ALARM" = "1" ]; then
    _count=${SUMMARY_ALARMS:-0}
    if [ "${ALARM_LINES:-0}" -gt "$_count" ]; then _count=$ALARM_LINES; fi
    _first=$(alarm_first)
    [ -n "$_first" ] || _first="see Frama-C log"
    emit "$VERSION" FAIL "${_count} alarm(s)" \
        "Eva alarm(s): $_first (possible runtime error, not a counterexample)"
fi

if [ -n "$SUMMARY_ALARMS" ] && [ "$SUMMARY_ALARMS" -eq 0 ] &&
   grep -q '\[eva:summary\]' "$LOG" 2>/dev/null; then
    emit "$VERSION" PASS "0 alarms" \
        "Eva finished with no runtime-error alarm in the analyzed scope (not an ACSL proof)"
fi

if grep -q '\[eva:summary\]' "$LOG" 2>/dev/null; then
    emit "$VERSION" PASS "0 alarms" \
        "Eva finished with no runtime-error alarm in the analyzed scope (not an ACSL proof)"
fi

_err=$(grep -E '^\[kernel\]' "$LOG" 2>/dev/null | head -1 | sed 's/^[[:space:]]*//')
[ -n "$_err" ] || _err="no Eva summary in output (exit $rc)"
emit "$VERSION" ERROR "-" "no Frama-C analysis result: $_err"
