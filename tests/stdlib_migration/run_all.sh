#!/bin/sh
# Aggregate E2E gate for issue #250 (stdlib migration), part H.
#
#   sh tests/stdlib_migration/run_all.sh
#
# Runs the six sibling migration gates, each from the repository root under a
# hard per-gate timeout, and prints one canonical result line:
#
#   MIGRATION250 <cases> <pass> <fail>
#
# A gate is discovered at the first existing path of:
#   tests/stdlib_migration/<gate>/run.sh
#   tests/stdlib_migration/<gate>/run_all.sh
#   tests/stdlib_migration/run_<gate>.sh
#   tests/stdlib_migration/<gate>.sh
#
# The authoritative gate record is the LAST line in its captured stdout that
# contains MIGRATION250 and ends in three non-negative integers, e.g.
# "MIGRATION250_CHECKED_STRING 12 12 0" or "final=MIGRATION250 12 11 1".
# Any prefix before MIGRATION250 is stripped; the last three integers are
# <cases> <pass> <fail>. pass+fail must equal cases and cases must be > 0.
# A gate that exits non-zero is a failure even if it reports fail=0.
# A gate with no canonical record is counted as ONE gate-level case, whose
# pass/fail is decided solely by its exit status (printed as NO_SUMMARY).
#
# Missing gates are reported as NOT_TESTED and are NEVER counted as passes.
# The aggregate exits 0 only when all six gates were found and every counted
# case passed; missing, malformed, zero-case or failing gates fail closed.
# Full per-gate stdout/stderr is kept under build/stdlib_migration/<gate>.log.

set -u

HERE=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd) || exit 1
ROOT=$(CDPATH= cd -- "$HERE/../.." && pwd) || exit 1
cd "$ROOT" || exit 1

# Fixed environment: no caller PATH, TMPDIR or toolchain override leaks in.
RESTRICTED_PATH=/usr/bin:/bin:/usr/sbin:/sbin:/opt/homebrew/bin:/usr/local/bin
PATH=$RESTRICTED_PATH
export PATH
. "$ROOT/scripts/portable_timeout.sh"
CPLUS_CLANG=/usr/bin/clang
export CPLUS_CLANG
LC_ALL=C
export LC_ALL

TIMEOUT_SECONDS=600
KILL_AFTER=10
GATES="checked_string modern_string containers_json checked_crt modern_datastack name_collision"

OUT="$ROOT/build/stdlib_migration"
mkdir -p "$OUT" || exit 1

if ! command -v timeout >/dev/null 2>&1; then
    echo "migration250: 'timeout' not found; refusing an unbounded run" >&2
    exit 1
fi

is_uint() {
    case "$1" in ''|*[!0-9]*) return 1 ;; *) return 0 ;; esac
}

find_runner() {
    _g=$1
    for _c in "$HERE/$_g/run.sh" "$HERE/$_g/run_all.sh" \
              "$HERE/run_$_g.sh" "$HERE/$_g.sh"; do
        if [ -f "$_c" ]; then
            printf '%s\n' "$_c"
            return 0
        fi
    done
    return 1
}

printf 'migration250 aggregate: gates=6 timeout=%ss PATH=%s\n' \
    "$TIMEOUT_SECONDS" "$RESTRICTED_PATH"
printf '%-20s %8s %7s %6s %s\n' gate cases pass fail status

total_cases=0
total_pass=0
total_fail=0
not_tested=0
hard_fail=0
found=0

for _gate in $GATES; do
    _runner=$(find_runner "$_gate") || _runner=
    if [ -z "$_runner" ]; then
        printf '%-20s %8s %7s %6s %s\n' "$_gate" - - - NOT_TESTED
        echo "NOT_TESTED $_gate no runner found (run.sh/run_all.sh/run_$_gate.sh/$_gate.sh)"
        not_tested=$((not_tested + 1))
        continue
    fi
    found=$((found + 1))

    _log="$OUT/$_gate.log"
    _rc=0
    if [ -x "$_runner" ]; then
        ( cd "$ROOT" && timeout -k "$KILL_AFTER" "$TIMEOUT_SECONDS" "$_runner" ) \
            >"$_log" 2>&1 || _rc=$?
    else
        ( cd "$ROOT" && timeout -k "$KILL_AFTER" "$TIMEOUT_SECONDS" sh "$_runner" ) \
            >"$_log" 2>&1 || _rc=$?
    fi

    _gcases=0
    _gpass=0
    _gfail=0
    _status=OK
    _line=$(grep -E 'MIGRATION250' "$_log" | grep -E '[0-9]+ [0-9]+ [0-9]+$' | tail -n 1)
    if [ -n "$_line" ]; then
        case "$_line" in *MIGRATION250*) _line="MIGRATION250${_line##*MIGRATION250}" ;; esac
        set -- $_line
        if [ "$#" -ge 4 ]; then
            shift $(( $# - 3 ))
        fi
        if [ "$#" -ne 3 ] || ! is_uint "$1" || ! is_uint "$2" || ! is_uint "$3"; then
            _status=MALFORMED
        elif [ "$2" -gt "$1" ] || [ $(( $2 + $3 )) -ne "$1" ]; then
            _status=MALFORMED
        elif [ "$1" -eq 0 ]; then
            _status=ZERO_CASES
        else
            _gcases=$1; _gpass=$2; _gfail=$3
            if [ "$_gfail" -ne 0 ] || [ "$_rc" -ne 0 ]; then
                _status=FAIL
            fi
        fi
    else
        # No canonical record: a gate-level case, judged by exit status only.
        _gcases=1
        if [ "$_rc" -eq 0 ]; then
            _gpass=1
        else
            _gfail=1
            _status=FAIL
        fi
        echo "NO_SUMMARY $_gate counted 1 gate-level case (rc=$_rc)"
    fi

    if [ "$_status" = MALFORMED ] || [ "$_status" = ZERO_CASES ]; then
        echo "migration250: $_gate rc=$_rc $_status" >&2
        tail -n 5 "$_log" | sed 's/^/  | /' >&2
        _gcases=1; _gpass=0; _gfail=1
    elif [ "$_status" = FAIL ]; then
        echo "migration250: $_gate rc=$_rc cases=$_gcases pass=$_gpass fail=$_gfail" >&2
        tail -n 5 "$_log" | sed 's/^/  | /' >&2
    fi
    if [ "$_status" != OK ]; then
        hard_fail=1
    fi

    total_cases=$((total_cases + _gcases))
    total_pass=$((total_pass + _gpass))
    total_fail=$((total_fail + _gfail))
    printf '%-20s %8s %7s %6s %s\n' \
        "$_gate" "$_gcases" "$_gpass" "$_gfail" "$_status"
done

printf '%-20s %8s %7s %6s %s\n' \
    TOTAL "$total_cases" "$total_pass" "$total_fail" \
    "$([ "$hard_fail" -eq 0 ] && [ "$not_tested" -eq 0 ] && printf OK || printf FAIL)"

printf '\n'
printf 'MIGRATION250 %s %s %s\n' "$total_cases" "$total_pass" "$total_fail"
printf 'migration250: found=%s/6 not_tested=%s hard_fail=%s logs=%s/<gate>.log\n' \
    "$found" "$not_tested" "$hard_fail" "$OUT"

if [ "$found" -eq 0 ]; then
    echo "migration250: no sibling gates found; zero gates is never a pass" >&2
fi
if [ "$hard_fail" -ne 0 ] || [ "$not_tested" -ne 0 ]; then
    exit 1
fi
exit 0
