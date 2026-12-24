#!/bin/sh
# Independent verification of C+ programs with Frama-C Eva (issue #383).
#
# Lowers each case with `c+ -c --emit-c`, hands the lowered C plus the C+
# runtime model to tools/verify/backends/frama-c.sh (Frama-C Eva), and compares
# the backend verdict with tests/verification/framac_manifest.txt.  Nothing in
# the normal build or tests/run_tests.sh calls it, and a missing tool skips
# instead of failing.
#
# Usage: tests/verification/run_frama_c.sh [options]
#   --require <0|1>   with 1, exit 3 when Frama-C is unavailable (default 0)
#   --report <file>   write a Markdown report
#   --json <file>     write a machine-readable JSON report
#   --case <name>     run only the manifest rows whose case file matches
#   --unwind <n>      accepted for symmetry; Eva is not bounded by an unwinding
#   --timeout <s>     per-case time limit in seconds (default 120)
#
# Environment: CPLUS_BIN (default build/c+), FRAMAC_BIN (default `frama-c` on
# PATH), VERIFY_TIMEOUT.
#
# Statuses, kept distinct on purpose:
#   PASS          Eva finished without raising a runtime-error alarm
#   FAIL          Eva raised at least one alarm (a possible runtime error, not
#                 a concrete counterexample)
#   UNKNOWN       time limit reached
#   UNSUPPORTED   Frama-C cannot parse the lowered C, a reachable C+ runtime
#                 entry point has no model, or --runtime asked for E-ACSL
#   REJECTED      c+ refused to lower the program
#   ERROR         verification infrastructure failed
#
# Exit codes: 0 all rows agree (or a clean skip), 1 disagreement/ERROR,
# 2 usage error, 3 Frama-C unavailable with --require 1.

set -u

ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
HERE="$ROOT/tests/verification"
CASES="$HERE/cases"
MODEL="$HERE/model/cplus_runtime_model.c"
OUT="$HERE/out"
CPLUS=${CPLUS_BIN:-"$ROOT/build/c+"}
FRAMAC=${FRAMAC_BIN:-}
LIMIT=${VERIFY_TIMEOUT:-120}
UNWIND=${VERIFY_UNWIND:-12}
REQUIRE=0
REPORT=""
JSON=""
ONLY=""

usage() {
    sed -n '2,35p' "$0" | sed 's/^# \{0,1\}//'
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

if [ -z "$FRAMAC" ]; then
    FRAMAC=$(command -v frama-c 2>/dev/null || true)
fi
if [ -z "$FRAMAC" ] || [ ! -x "$FRAMAC" ] || ! "$FRAMAC" -version >/dev/null 2>&1; then
    echo "SKIP: Frama-C not available (set FRAMAC_BIN, or install Frama-C)."
    echo "      This suite is optional and is not part of the normal build."
    [ "$REQUIRE" = "1" ] && exit 3
    exit 0
fi

FRAMAC_VERSION=$("$FRAMAC" -version 2>&1 | head -1)
mkdir -p "$OUT"

ADAPTER="$ROOT/tools/verify/backends/frama-c.sh"
MANIFEST="$HERE/framac_manifest.txt"

jget() {
    if [ "$2" = "detail" ]; then
        printf '%s' "$1" | sed -n 's/.*"detail"[[:space:]]*:[[:space:]]*"\(.*\)"}.*/\1/p'
    else
        printf '%s' "$1" | sed -n "s/.*\"$2\"[[:space:]]*:[[:space:]]*\"\\([^\"]*\\)\".*/\\1/p"
    fi
}

sha256() {
    if command -v sha256sum >/dev/null 2>&1; then
        sha256sum "$1" | awk '{print $1}'
    else
        shasum -a 256 "$1" | awk '{print $1}'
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
    BACKEND_LOG="$OUT/$STEM.framac.log"
    rm -f "$LOWERED" "$LOWER_LOG" "$BACKEND_LOG"

    MODE_FLAG=""
    [ "$MODE" = "legacy" ] && MODE_FLAG="--legacy-c"
    if "$CPLUS" -c $MODE_FLAG --emit-c "$LOWERED" -o "$OUT/$STEM.o" \
            "$CASES/$CASE" >"$LOWER_LOG" 2>&1; then
        ADAPTER_OUT=$(FRAMAC_BIN="$FRAMAC" sh "$ADAPTER" --lowered "$LOWERED" \
            --model "$MODEL" --mode "$MODE" --unwind "$UNWIND" \
            --timeout "$LIMIT" 2>"$BACKEND_LOG")
        if [ $? -ne 0 ] || [ -z "$ADAPTER_OUT" ]; then
            STATUS=ERROR
            DETAIL="Frama-C adapter failed (see $BACKEND_LOG)"
            PROPERTIES="-"
        else
            STATUS=$(jget "$ADAPTER_OUT" status)
            DETAIL=$(jget "$ADAPTER_OUT" detail)
            PROPERTIES=$(jget "$ADAPTER_OUT" properties)
        fi
        LOWER_SHA=$(sha256 "$LOWERED")
        SRC_SHA=$(sha256 "$CASES/$CASE")
    else
        STATUS=REJECTED
        DETAIL=$(grep -m1 -E 'error|warning' "$LOWER_LOG" |
                 sed -E 's/^.*: (error|warning): /\1: /' | cut -c1-120)
        PROPERTIES="-"
        SRC_SHA=$(sha256 "$CASES/$CASE")
        LOWER_SHA="-"
    fi
    [ -n "${PROPERTIES:-}" ] || PROPERTIES="-"
    [ -n "${LOWER_SHA:-}" ] || LOWER_SHA="-"

    WANT=PASS
    case $EXPECT in
        verified) [ "$STATUS" = "PASS" ] || WANT=FAIL ;;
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
    ROWS="$ROWS| $CASE | $MODE | $EXPECT | $STATUS | $PROPERTIES | ${SRC_SHA:--} | $DETAIL |
"
    _jd=$(printf '%s' "$DETAIL" | sed -e 's/\\/\\\\/g' -e 's/"/\\"/g' | tr '\n' ' ')
    JSON_ROWS="$JSON_ROWS  {\"case\": \"$CASE\", \"mode\": \"$MODE\", \"expected\": \"$EXPECT\", \"status\": \"$STATUS\", \"properties\": \"$PROPERTIES\", \"source_sha256\": \"${SRC_SHA:--}\", \"lowered_sha256\": \"$LOWER_SHA\", \"detail\": \"$_jd\"},
"
done < "$MANIFEST"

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
echo "note: PASS here means Eva raised no runtime-error alarm in its analyzed scope."
echo "      It is not an ACSL proof, and WP/E-ACSL are not claimed by this backend."
echo "backend: $FRAMAC_VERSION"

if [ -n "$REPORT" ]; then
    {
        echo "# Independent verification report (Frama-C Eva)"
        echo
        echo "Generated by \`tests/verification/run_frama_c.sh\`."
        echo
        echo "- Backend: $FRAMAC_VERSION ($FRAMAC)"
        echo "- Compiler: $CPLUS"
        echo "- Model: $MODEL"
        echo "- Command: frama-c -eva -eva-precision 4 -eva-no-alloc-returns-null -main main <lowered.c> <model.c>"
        echo "- Per-case time limit: ${LIMIT}s"
        echo "- Result: $STATUS_LINE"
        echo
        echo "PASS means Eva finished without raising a runtime-error alarm in its"
        echo "analyzed scope. FAIL means an Eva alarm was raised: a possible runtime"
        echo "error, not a concrete counterexample. Neither is an ACSL proof."
        echo
        echo "| case | mode | expected | status | alarms | source sha256 | first alarm |"
        echo "| --- | --- | --- | --- | --- | --- | --- |"
        printf '%s' "$ROWS"
    } > "$REPORT"
    echo "report: $REPORT"
fi

if [ -n "$JSON" ]; then
    {
        echo "{"
        echo "  \"schema\": \"cplus.verify.frama-c/1\","
        echo "  \"backend\": \"frama-c\","
        echo "  \"tool\": \"$FRAMAC\","
        echo "  \"tool_version\": \"$FRAMAC_VERSION\","
        echo "  \"model\": \"$MODEL\","
        echo "  \"command\": \"frama-c -eva -eva-precision 4 -eva-no-alloc-returns-null -main main <lowered.c> <model.c>\","
        echo "  \"timeout_seconds\": $LIMIT,"
        echo "  \"result\": \"$STATUS_LINE\","
        echo "  \"rows\": ["
        printf '%s' "$JSON_ROWS" | sed '$ s/,$//'
        echo "  ]"
        echo "}"
    } > "$JSON"
    echo "json: $JSON"
fi

exit $rc
