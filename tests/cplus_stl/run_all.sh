#!/bin/sh
# C+ STL extension aggregate gate: discover and run every sibling STL gate.
#
# Usage:
#   CPLUS_BIN=/path/to/c+ sh tests/cplus_stl/run_all.sh
#   CPLUS_STL_GATE_TIMEOUT=900 CPLUS_STL_ALL_OUT=/tmp/stl-logs sh tests/cplus_stl/run_all.sh
#
# Always prints one canonical last stdout line:
#   CPLUS_STL_ALL <cases> <pass> <fail>
#
# Discovery: for each of the ten known gates the first existing runner wins:
#   tests/cplus_stl/run_<gate>.sh
#   tests/cplus_stl/<gate>/run.sh
#   tests/cplus_stl/<gate>/run_all.sh
# A missing runner is reported as NOT_TESTED and is never a pass.
#
# Each runner is invoked from the repository root under a bounded 'timeout -k'
# deadline. If no timeout utility is available, this gate fails closed rather
# than running unbounded. Gate output is captured under CPLUS_STL_ALL_OUT
# (default: build/cplus_stl_allgates/<gate>.log).
#
# The authoritative record is the LAST captured line containing CPLUS_STL and
# ending in three non-negative integers "<cases> <pass> <fail>"; a gate-specific
# marker such as CPLUS_STL_POLICIES is preferred if present. CPLUS_STL_ALL lines
# are excluded. pass+fail must equal cases and cases must be > 0. Malformed,
# zero-case, no-summary, self-reported NOT_TESTED, timed-out and non-zero-exit
# gates all fail closed. POSIX sh only; no Python, no stub gates.

set -u

HERE=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd) || exit 1
ROOT=$(CDPATH= cd -- "$HERE/../.." && pwd) || exit 1
cd "$ROOT" || exit 1

# Fixed environment: caller PATH/TMPDIR/toolchain overrides cannot change what
# a gate measures. CPLUS_BIN is deliberately passed through when provided.
PATH=/usr/bin:/bin:/usr/sbin:/sbin:/opt/homebrew/bin:/usr/local/bin
export PATH
. "$ROOT/scripts/portable_timeout.sh"
LC_ALL=C
export LC_ALL
if [ -n "${CPLUS_BIN:-}" ]; then
    export CPLUS_BIN
fi

GATES="policies templates seq assoc views adaptors oldnew cpp_compat abi_compat no_heap"
TIMEOUT_SECONDS=${CPLUS_STL_GATE_TIMEOUT:-600}
KILL_AFTER=${CPLUS_STL_GATE_KILL_AFTER:-10}
OUT=${CPLUS_STL_ALL_OUT:-$ROOT/build/cplus_stl_allgates}

is_uint() {
    case "$1" in
        ''|*[!0-9]*) return 1 ;;
        *) return 0 ;;
    esac
}

emit_canonical() {
    printf 'CPLUS_STL_ALL %s %s %s\n' "$1" "$2" "$3"
}

if ! is_uint "$TIMEOUT_SECONDS" || [ "$TIMEOUT_SECONDS" -lt 1 ] ||
   ! is_uint "$KILL_AFTER" || [ "$KILL_AFTER" -lt 1 ]; then
    echo "cplus_stl_all: timeout settings must be positive integers" >&2
    emit_canonical 0 0 0
    exit 1
fi

if ! timeout -k 1 1 true >/dev/null 2>&1; then
    echo "cplus_stl_all: 'timeout -k' unavailable; refusing an unbounded run" >&2
    emit_canonical 0 0 0
    exit 1
fi

mkdir -p "$OUT" || {
    echo "cplus_stl_all: cannot create log directory $OUT" >&2
    emit_canonical 0 0 0
    exit 1
}

find_runner() {
    _g=$1
    for _c in "$HERE/run_$_g.sh" "$HERE/$_g/run.sh" "$HERE/$_g/run_all.sh"; do
        if [ -f "$_c" ]; then
            printf '%s\n' "$_c"
            return 0
        fi
    done
    return 1
}

gate_marker() {
    printf '%s' "$1" | tr '[:lower:]' '[:upper:]'
}

printf 'cplus_stl_all: gates=10 timeout=%ss kill-after=%ss PATH=%s\n' \
    "$TIMEOUT_SECONDS" "$KILL_AFTER" "$PATH"
printf '%-12s %7s %6s %5s %-11s %s\n' gate cases pass fail status runner

total_cases=0
total_pass=0
total_fail=0
not_tested=0
hard_fail=0
found=0

for gate in $GATES; do
    runner=$(find_runner "$gate") || runner=
    if [ -z "$runner" ]; then
        printf '%-12s %7s %6s %5s %-11s %s\n' \
            "$gate" - - - NOT_TESTED 'no runner'
        echo "NOT_TESTED $gate: no sibling runner found"
        not_tested=$((not_tested + 1))
        hard_fail=1
        continue
    fi
    found=$((found + 1))
    marker=CPLUS_STL_$(gate_marker "$gate")
    log="$OUT/$gate.log"
    rc=0
    if [ -x "$runner" ]; then
        timeout -k "$KILL_AFTER" "$TIMEOUT_SECONDS" "$runner" >"$log" 2>&1 || rc=$?
    else
        timeout -k "$KILL_AFTER" "$TIMEOUT_SECONDS" sh "$runner" >"$log" 2>&1 || rc=$?
    fi

    # Prefer the gate-specific marker; fall back to any CPLUS_STL summary.
    line=$(grep -E "$marker [0-9]+ [0-9]+ [0-9]+[[:space:]]*\$" "$log" 2>/dev/null | tail -n 1)
    if [ -z "$line" ]; then
        line=$(grep -E 'CPLUS_STL[A-Z_]* [0-9]+ [0-9]+ [0-9]+[[:space:]]*$' "$log" 2>/dev/null |
               grep -v 'CPLUS_STL_ALL ' | tail -n 1)
    fi

    gcases=0
    gpass=0
    gfail=0
    status=OK
    if [ -n "$line" ]; then
        set -- $line
        if [ "$#" -ge 3 ]; then
            shift $(( $# - 3 ))
        fi
        if [ "$#" -ne 3 ] || ! is_uint "$1" || ! is_uint "$2" || ! is_uint "$3" ||
           [ "$2" -gt "$1" ] || [ $(( $2 + $3 )) -ne "$1" ]; then
            status=MALFORMED
        elif [ "$1" -eq 0 ]; then
            status=ZERO_CASES
        else
            gcases=$1; gpass=$2; gfail=$3
            if [ "$rc" -eq 124 ] || [ "$rc" -eq 137 ]; then
                status=TIMEOUT
            elif [ "$gfail" -ne 0 ] || [ "$rc" -ne 0 ]; then
                status=FAIL
            fi
        fi
    elif grep -q 'NOT_TESTED' "$log" 2>/dev/null; then
        status=NOT_TESTED
    else
        status=NO_SUMMARY
    fi

    case "$status" in
        OK) ;;
        *)
            hard_fail=1
            echo "cplus_stl_all: $gate rc=$rc $status" >&2
            tail -n 5 "$log" | sed 's/^/  | /' >&2
            ;;
    esac
    case "$status" in
        NOT_TESTED)
            echo "NOT_TESTED $gate: runner reported NOT_TESTED (rc=$rc)"
            not_tested=$((not_tested + 1))
            ;;
        MALFORMED|ZERO_CASES|NO_SUMMARY)
            gcases=1; gpass=0; gfail=1
            ;;
    esac

    total_cases=$((total_cases + gcases))
    total_pass=$((total_pass + gpass))
    total_fail=$((total_fail + gfail))
    printf '%-12s %7s %6s %5s %-11s %s\n' \
        "$gate" "$gcases" "$gpass" "$gfail" "$status" "$runner"
done

if [ "$found" -eq 0 ]; then
    echo "cplus_stl_all: no sibling gates found; zero gates is never a pass" >&2
fi

status=OK
if [ "$hard_fail" -ne 0 ] || [ "$not_tested" -ne 0 ]; then
    status=FAIL
fi
printf '%-12s %7s %6s %5s %-11s %s\n' \
    TOTAL "$total_cases" "$total_pass" "$total_fail" "$status" "$found/10 found"
printf '\n'
emit_canonical "$total_cases" "$total_pass" "$total_fail"
printf 'cplus_stl_all: found=%s/10 not_tested=%s hard_fail=%s logs=%s/<gate>.log\n' \
    "$found" "$not_tested" "$hard_fail" "$OUT"

if [ "$status" = FAIL ]; then
    exit 1
fi
exit 0
