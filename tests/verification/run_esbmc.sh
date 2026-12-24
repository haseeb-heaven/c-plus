#!/bin/sh
# Independent verification of C+ programs with ESBMC (issue #285).
#
# The suite lowers each case with `c+ build -c --emit-c`, hands the lowered C
# plus tests/verification/model/cplus_runtime_model.c to ESBMC, and compares
# the backend's verdict with what tests/verification/cases/manifest.txt says
# the case is.  It is opt-in: nothing in the normal build or tests/run_tests.sh
# calls it, and a missing tool skips instead of failing.
#
# Usage: tests/verification/run_esbmc.sh [options]
#   --require <0|1>   with 1, exit 3 when ESBMC is unavailable (default 0)
#   --report <file>   write a Markdown report
#   --json <file>     write a JSON report
#   --case <name>     run only the manifest rows whose case file matches
#   --unwind <n>      loop unwinding bound (default 12)
#   --timeout <s>     per-case time limit in seconds (default 120)
#
# Environment: CPLUS_BIN (default build/c+), ESBMC_BIN (default `esbmc` on
# PATH), VERIFY_UNWIND, VERIFY_TIMEOUT.
#
# Statuses, kept distinct on purpose:
#   BOUNDED_PASS  no violation found within the unwind bound (never a proof)
#   FAIL          the backend reported a counterexample
#   UNKNOWN       inconclusive: time limit hit, or the bound cut a loop short
#   UNSUPPORTED   a C+ runtime entry point has no model, so nothing is claimed
#   REJECTED      c+ refused to lower the program
#   ERROR         verification infrastructure failed (not a verdict on the code)
#
# Exit codes: 0 all rows agree (or a clean skip), 1 disagreement/ERROR,
# 2 usage error, 3 ESBMC unavailable with --require 1.

set -u

ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
HERE="$ROOT/tests/verification"
CASES="$HERE/cases"
MODEL="$HERE/model/cplus_runtime_model.c"
OUT="$HERE/out"
CPLUS=${CPLUS_BIN:-"$ROOT/build/c+"}
ESBMC=${ESBMC_BIN:-}
UNWIND=${VERIFY_UNWIND:-12}
LIMIT=${VERIFY_TIMEOUT:-120}
REQUIRE=0
REPORT=""
JSON=""
ONLY=""

usage() {
    sed -n '2,30p' "$0" | sed 's/^# \{0,1\}//'
}

need_value() {
    [ $# -ge 2 ] && [ -n "$2" ] || { echo "error: option $1 requires a value" >&2; usage >&2; exit 2; }
}

while [ $# -gt 0 ]; do
    case $1 in
        --require) need_value "$@"; REQUIRE=$2; shift 2 ;;
        --report) need_value "$@"; REPORT=$2; shift 2 ;;
        --json) need_value "$@"; JSON=$2; shift 2 ;;
        --case) need_value "$@"; ONLY=$2; shift 2 ;;
        --unwind) need_value "$@"; UNWIND=$2; shift 2 ;;
        --timeout) need_value "$@"; LIMIT=$2; shift 2 ;;
        -h|--help) usage; exit 0 ;;
        *) echo "error: unknown option $1" >&2; usage >&2; exit 2 ;;
    esac
done

if [ ! -x "$CPLUS" ]; then
    echo "error: C+ compiler not found at $CPLUS" >&2
    exit 2
fi

if [ -z "$ESBMC" ]; then
    ESBMC=$(command -v esbmc 2>/dev/null || true)
fi
if [ -z "$ESBMC" ] || [ ! -x "$ESBMC" ] || ! "$ESBMC" --version >/dev/null 2>&1; then
    echo "SKIP: ESBMC not available (set ESBMC_BIN, or install ESBMC 8.x)."
    echo "      This suite is optional and is not part of the normal build."
    [ "$REQUIRE" = "1" ] && exit 3
    exit 0
fi

mkdir -p "$OUT"

# The backend run and its classification live in the ESBMC adapter that
# `c+ verify` also uses, so both paths share one implementation.
ADAPTER="$ROOT/tools/verify/backends/esbmc.sh"

jget() {
    if [ "$2" = "detail" ]; then
        printf '%s' "$1" | sed -n 's/.*"detail"[[:space:]]*:[[:space:]]*"\(.*\)"}.*/\1/p'
    else
        printf '%s' "$1" | sed -n "s/.*\"$2\"[[:space:]]*:[[:space:]]*\"\\([^\"]*\\)\".*/\\1/p"
    fi
}

matches() {
    [ -z "$ONLY" ] && return 0
    case $1 in
        *"$ONLY"*) return 0 ;;
    esac
    return 1
}

TOTAL=0
AGREE=0
DISAGREE=0
ROWS=""
JSON_ROWS=""

while IFS= read -r line; do
    case $line in
        ''|'#'*) continue ;;
    esac
    set -- $line
    CASE=$1
    MODE=$2
    EXPECT=$3
    matches "$CASE" || continue

    STEM=$(basename "$CASE" .cp)-$MODE
    TOTAL=$((TOTAL + 1))
    LOWERED="$OUT/$STEM.c"
    LOWER_LOG="$OUT/$STEM.lower.log"
    BACKEND_LOG="$OUT/$STEM.esbmc.log"
    rm -f "$LOWERED" "$LOWER_LOG" "$BACKEND_LOG"

    MODE_FLAG=""
    [ "$MODE" = "legacy" ] && MODE_FLAG="--legacy-c"
    if "$CPLUS" build -c $MODE_FLAG --emit-c "$LOWERED" -o "$OUT/$STEM.o" \
            "$CASES/$CASE" >"$LOWER_LOG" 2>&1; then
        ADAPTER_OUT=$(ESBMC_BIN="$ESBMC" sh "$ADAPTER" --lowered "$LOWERED" \
            --model "$MODEL" --unwind "$UNWIND" --timeout "$LIMIT" 2>"$BACKEND_LOG")
        if [ $? -ne 0 ] || [ -z "$ADAPTER_OUT" ]; then
            STATUS=ERROR
            DETAIL="ESBMC adapter failed (see $BACKEND_LOG)"
            PROPERTIES="-"
        else
            STATUS=$(jget "$ADAPTER_OUT" status)
            DETAIL=$(jget "$ADAPTER_OUT" detail)
            PROPERTIES=$(jget "$ADAPTER_OUT" properties)
        fi
    else
        STATUS=REJECTED
        DETAIL=$(grep -m1 -E 'error|warning' "$LOWER_LOG" |
                 sed -E 's/^.*: (error|warning): /\1: /' | cut -c1-120)
        PROPERTIES="-"
    fi
    [ -n "${PROPERTIES:-}" ] || PROPERTIES="-"

    WANT=PASS
    case $EXPECT in
        verified) [ "$STATUS" = "BOUNDED_PASS" ] || WANT=FAIL ;;
        falsified) [ "$STATUS" = "FAIL" ] || WANT=FAIL ;;
        rejected) [ "$STATUS" = "REJECTED" ] || WANT=FAIL ;;
        unsupported) [ "$STATUS" = "UNSUPPORTED" ] || WANT=FAIL ;;
        *) WANT=FAIL; DETAIL="$DETAIL (unknown expectation: $EXPECT)" ;;
    esac
    if [ "$WANT" = "PASS" ]; then
        AGREE=$((AGREE + 1))
        MARK=ok
    else
        DISAGREE=$((DISAGREE + 1))
        MARK=MISMATCH
    fi
    printf '  %-9s %-24s %-7s expect %-11s got %-12s %s\n' \
        "$MARK" "$CASE" "$MODE" "$EXPECT" "$STATUS" "$PROPERTIES"
    ROWS="$ROWS| $CASE | $MODE | $EXPECT | $STATUS | $PROPERTIES | $DETAIL |
"
    JSON_ROWS="$JSON_ROWS  {\"case\": \"$CASE\", \"mode\": \"$MODE\", \"expected\": \"$EXPECT\", \"status\": \"$STATUS\", \"properties\": \"$PROPERTIES\", \"detail\": \"$(printf '%s' "$DETAIL" | sed 's/"/\\"/g')\"},\n"
done < "$CASES/manifest.txt"

if [ "$TOTAL" -eq 0 ]; then
    echo "error: no manifest rows matched" >&2
    exit 2
fi

STATUS_LINE="independent verification: $AGREE/$TOTAL rows agree with the manifest"
if [ "$DISAGREE" -eq 0 ]; then
    echo "PASS: $STATUS_LINE"
    rc=0
else
    echo "FAIL: $STATUS_LINE ($DISAGREE disagreement(s))"
    rc=1
fi
echo "note: verified here means BOUNDED PASS at unwind $UNWIND, not a proof."

if [ -n "$REPORT" ]; then
    {
        echo "# Independent verification report (ESBMC)"
        echo
        echo "Generated by \`tests/verification/run_esbmc.sh\`."
        echo
        echo "- Backend: $("$ESBMC" --version 2>&1 | head -1)"
        echo "- Compiler: $CPLUS"
        echo "- Unwind bound: $UNWIND, per-case time limit: ${LIMIT}s"
        echo "- Result: $STATUS_LINE"
        echo
        echo "BOUNDED_PASS means no violation was found at this bound. It is not"
        echo "a proof, and a green row says nothing about executions longer than"
        echo "the bound."
        echo
        echo "| case | mode | expected | status | failed properties | first failure |"
        echo "| --- | --- | --- | --- | --- | --- |"
        printf '%s' "$ROWS"
    } > "$REPORT"
    echo "report: $REPORT"
fi

if [ -n "$JSON" ]; then
    {
        echo "["
        printf "$JSON_ROWS" | sed '$ s/,$//'
        echo "]"
    } > "$JSON"
    echo "json: $JSON"
fi

exit $rc
