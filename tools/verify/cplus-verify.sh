#!/bin/sh
# C+ verification orchestrator (issue #285; Frama-C backend issue #383).
#
# Lowers a C+ source with `c+ -c --emit-c`, then runs the requested
# backends in tools/verify/backends/, reporting one explicit status each.
# Usage: c+ verify [options] <file.cp>
#   --backend frama-c|esbmc|all   backend selection (default all)
#   --runtime                     runtime verification (E-ACSL) where supported;
#                                 ESBMC and Frama-C report UNSUPPORTED
#   --report json                 machine-readable report on stdout
#   --unwind <n> / --timeout <s>  bound (12) and per-backend limit (120)
#   --legacy-c | --require | --list | -h
#   --cplus <path>                path to c+ (passed by the driver)
# Environment: ESBMC_BIN/FRAMAC_BIN override discovery; CPLUS_BIN the compiler.
# Frama-C: Eva value analysis only (alarms -> FAIL); WP/E-ACSL not supported.
# Statuses: PROVEN PASS BOUNDED_PASS FAIL UNKNOWN UNSUPPORTED ERROR UNAVAILABLE
# REJECTED (docs/VERIFICATION.md); BOUNDED_PASS and Eva PASS are not proofs.
# Exit codes: 0 all available backends passed, 1 FAIL, 2 usage error or c+
# rejected the source, 3 requested backend unavailable (always with --require),
# 4 ERROR, 5 inconclusive (UNKNOWN/UNSUPPORTED).

set -u

ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
BACKENDS_DIR="$ROOT/tools/verify/backends"
MODEL="$ROOT/tests/verification/model/cplus_runtime_model.c"

CPLUS=${CPLUS_BIN:-"$ROOT/build/c+"}
BACKEND_SEL=all
RUNTIME=0
REPORT=""
UNWIND=${VERIFY_UNWIND:-12}
LIMIT=${VERIFY_TIMEOUT:-120}
LEGACY=0
REQUIRE=0
LIST=0
SOURCE=""

usage() {
    awk 'NR > 1 { if (!/^#/) exit; sub(/^# ?/, ""); print }' "$0"
}

jget() {
    if [ "$2" = "detail" ]; then
        printf '%s' "$1" | sed -n 's/.*"detail"[[:space:]]*:[[:space:]]*"\(.*\)"}.*/\1/p'
    else
        printf '%s' "$1" | sed -n "s/.*\"$2\"[[:space:]]*:[[:space:]]*\"\\([^\"]*\\)\".*/\\1/p"
    fi
}

json_escape() {
    printf '%s' "$1" | sed -e 's/\\/\\\\/g' -e 's/"/\\"/g' | tr '\n' ' '
}

need_value() {
    [ $# -ge 2 ] && [ -n "$2" ] || { echo "error: option $1 requires a value" >&2; usage >&2; exit 2; }
}

while [ $# -gt 0 ]; do
    case $1 in
        --backend) need_value "$@"; BACKEND_SEL=$2; shift 2 ;;
        --backend=*) BACKEND_SEL=${1#--backend=}; shift ;;
        --runtime) RUNTIME=1; shift ;;
        --report) need_value "$@"; REPORT=$2; shift 2 ;;
        --report=*) REPORT=${1#--report=}; shift ;;
        --unwind) need_value "$@"; UNWIND=$2; shift 2 ;;
        --timeout) need_value "$@"; LIMIT=$2; shift 2 ;;
        --legacy-c|--legacy) LEGACY=1; shift ;;
        --require) REQUIRE=1; shift ;;
        --list) LIST=1; shift ;;
        --list-backends) LIST=1; shift ;;
        --cplus) need_value "$@"; CPLUS=$2; shift 2 ;;
        -h|--help) usage; exit 0 ;;
        --) shift; break ;;
        -*) echo "error: unknown option $1" >&2; usage >&2; exit 2 ;;
        *) [ -z "$SOURCE" ] || { echo "error: verify takes one source file" >&2; exit 2; }; SOURCE=$1; shift ;;
    esac
done
if [ $# -gt 0 ] && [ -z "$SOURCE" ]; then SOURCE=$1; fi

case "$REPORT" in
    ''|json) ;;
    *) echo "error: unsupported --report format '$REPORT' (expected json)" >&2; exit 2 ;;
esac

case "$BACKEND_SEL" in
    all) REQUESTED="esbmc frama-c" ;;
    esbmc|frama-c) REQUESTED="$BACKEND_SEL" ;;
    *) echo "error: unknown backend '$BACKEND_SEL' (expected frama-c, esbmc or all)" >&2; exit 2 ;;
esac

# Bounded execution without GNU timeout, which macOS does not ship.
run_bounded() {
    _secs=$1; shift
    if command -v timeout >/dev/null 2>&1; then timeout "$_secs" "$@"; return $?; fi
    "$@" &
    _pid=$!
    ( _n=0; while [ "$_n" -lt "$_secs" ]; do sleep 1
        kill -0 "$_pid" 2>/dev/null || exit 0; _n=$((_n + 1)); done
      kill -9 "$_pid" 2>/dev/null ) &
    _watch=$!
    wait "$_pid"; _rc=$?
    kill "$_watch" 2>/dev/null; wait "$_watch" 2>/dev/null
    return $_rc
}

# An explicit ESBMC_BIN/FRAMAC_BIN is authoritative: if it is set but not
# executable, report the backend unavailable instead of silently falling back
# to PATH.
first_exec() {
    if [ -n "${1:-}" ]; then
        [ -x "$1" ] && printf '%s' "$1"
        return
    fi
    command -v "$2" 2>/dev/null || true
}

# Sets BIN and VERSION for a backend, or returns 1 when it is unavailable.
discover() {
    BIN=""; VERSION=""
    case $1 in
        esbmc) BIN=$(first_exec "${ESBMC_BIN:-}" esbmc)
               [ -n "$BIN" ] || return 1
               VERSION=$(run_bounded 30 "$BIN" --version 2>&1 | head -1) ;;
        frama-c) BIN=$(first_exec "${FRAMAC_BIN:-}" frama-c)
               [ -n "$BIN" ] || return 1
               VERSION=$(run_bounded 30 "$BIN" -version 2>&1 | head -1) ;;
        *) return 1 ;;
    esac
    [ -n "$VERSION" ]
}

add_unavailable() {
    JSON_BACKENDS="$JSON_BACKENDS{\"backend\":\"$1\",\"available\":false,\"version\":\"\",\"status\":\"UNAVAILABLE\",\"properties\":\"-\",\"detail\":\"$2\"},"
}

log() { printf '%s\n' "$*"; }
[ -n "$REPORT" ] && log() { printf '%s\n' "$*" >&2; }
exec 3>&1

if [ "$LIST" = "1" ]; then
    log "verification backends:"
    for b in esbmc frama-c; do
        if discover "$b"; then
            log "  $b  available  $VERSION  ($BIN)"
        else
            log "  $b  unavailable (not found on PATH; set ESBMC_BIN/FRAMAC_BIN)"
        fi
    done
    exit 0
fi

if [ -z "$SOURCE" ]; then
    echo "error: verify requires an input file" >&2
    usage >&2
    exit 2
fi

JSON_BACKENDS=""; AVAILABLE=0; MISSING=0
OVERALL=""; WORST_RANK=-1; WORST_EXIT=0

emit_json() {
    printf '{"schema":"cplus.verify/1","source":"%s","mode":"%s","runtime":%s,"unwind":%s,"lowered":%s,\n' \
        "$(json_escape "$SOURCE")" "$MODE_NAME" "$RUNTIME_BOOL" "$UNWIND" "$LOWERED_BOOL" >&3
    printf ' "backends":[%s],\n "summary":{"status":"%s","exit_code":%s}}\n' \
        "$JSON_BACKENDS" "$OVERALL" "$1" >&3
}

finish() {
    _code=$1
    if [ -n "$REPORT" ]; then emit_json "$_code"; fi
    if [ -n "$OVERALL" ] && [ "$OVERALL" != "REJECTED" ]; then
        log "result: $OVERALL"
    fi
    rm -rf "$WORKDIR"
    exit "$_code"
}

# Rank 0 = conclusive pass, then inconclusive, error, fail.
record() {
    _status=$1
    case $_status in
        PROVEN|PASS|BOUNDED_PASS) _rank=0; _exit=0 ;;
        UNKNOWN|UNSUPPORTED) _rank=1; _exit=5 ;;
        ERROR) _rank=2; _exit=4 ;;
        FAIL) _rank=3; _exit=1 ;;
        *) _rank=1; _exit=5 ;;
    esac
    if [ "$_rank" -gt "$WORST_RANK" ]; then
        WORST_RANK=$_rank
        WORST_EXIT=$_exit
        OVERALL=$_status
    fi
}

MODE_NAME="safe"; MODE_FLAG=""; RUNTIME_BOOL="false"; LOWERED_BOOL="false"
[ "$LEGACY" = "1" ] && MODE_NAME="legacy" && MODE_FLAG="--legacy-c"
[ "$RUNTIME" = "1" ] && RUNTIME_BOOL="true"

WORKDIR=$(mktemp -d "${TMPDIR:-/tmp}/cplus-verify.XXXXXX") || exit 2

# Discover before lowering: a run with no installed backend must report that
# honestly instead of failing on c+ setup.
AVAIL_LIST=""
for b in $REQUESTED; do
    if discover "$b" && [ -f "$BACKENDS_DIR/$b.sh" ]; then
        AVAILABLE=$((AVAILABLE + 1))
        AVAIL_LIST="$AVAIL_LIST $b"
        log "backend $b: $VERSION ($BIN)"
    else
        MISSING=$((MISSING + 1))
        log "backend $b: unavailable (tool or adapter missing; see tools/verify/backends/)"
    fi
done

if [ "$AVAILABLE" -eq 0 ]; then
    OVERALL="UNAVAILABLE"
    for b in $REQUESTED; do add_unavailable "$b" "$b not found on PATH"; done
    JSON_BACKENDS=${JSON_BACKENDS%,}
    log "error: no requested verification backend is installed"
    finish 3
fi
[ "$REQUIRE" = "1" ] && [ "$MISSING" -gt 0 ] && REQUIRE_MISSING=1 || REQUIRE_MISSING=0

if [ ! -x "$CPLUS" ]; then
    echo "error: C+ compiler not found at $CPLUS" >&2
    rm -rf "$WORKDIR"
    exit 2
fi

LOWERED="$WORKDIR/lowered.c"; LOWER_LOG="$WORKDIR/lower.log"
if "$CPLUS" -c $MODE_FLAG --emit-c "$LOWERED" -o "$WORKDIR/lowered.o" \
        "$SOURCE" >"$LOWER_LOG" 2>&1; then
    LOWERED_BOOL="true"
else
    OVERALL="REJECTED"
    _diag=$(grep -m1 -E 'error|warning' "$LOWER_LOG" |
            sed -E 's/^.*: (error|warning): /\1: /' | cut -c1-160)
    log "c+ rejected $SOURCE: $_diag"
    for b in $REQUESTED; do
        case " $AVAIL_LIST " in
            *" $b "*) _avail=true; _status=REJECTED; _detail=$_diag ;;
            *) _avail=false; _status=UNAVAILABLE; _detail="$b unavailable: tool not on PATH" ;;
        esac
        JSON_BACKENDS="$JSON_BACKENDS{\"backend\":\"$b\",\"available\":$_avail,\"version\":\"\",\"status\":\"$_status\",\"properties\":\"-\",\"detail\":\"$(json_escape "$_detail")\"},"
    done
    JSON_BACKENDS=${JSON_BACKENDS%,}
    finish 2
fi

_rtnote=""
[ "$RUNTIME" = "1" ] && _rtnote=", runtime verification requested"
log "verify $SOURCE ($MODE_NAME mode, unwind $UNWIND$_rtnote)"

for b in $AVAIL_LIST; do
    adapter="$BACKENDS_DIR/$b.sh"
    set -- --lowered "$LOWERED" --mode "$MODE_NAME" --unwind "$UNWIND" --timeout "$LIMIT"
    [ -f "$MODEL" ] && set -- "$@" --model "$MODEL"
    [ "$RUNTIME" = "1" ] && set -- "$@" --runtime
    _out=$(run_bounded "$((LIMIT + 10))" sh "$adapter" "$@" 2>"$WORKDIR/$b.err")
    _rc=$?
    _json=$(printf '%s\n' "$_out" | grep '^{' | head -1)
    if [ "$_rc" -eq 3 ] || [ -z "$_json" ]; then
        if [ "$_rc" -eq 3 ]; then
            _status=UNAVAILABLE
            _detail="$b unavailable"
        else
            _status=ERROR
            _detail="backend adapter produced no status (exit $_rc)"
        fi
        _version=""
        _props="-"
    else
        _status=$(jget "$_json" status)
        _detail=$(jget "$_json" detail)
        _props=$(jget "$_json" properties)
        _version=$(jget "$_json" version)
        [ -n "$_status" ] || _status=ERROR
        [ -n "$_detail" ] || _detail="-"
        [ -n "$_props" ] || _props="-"
        [ -n "$_version" ] || _version="-"
    fi
    JSON_BACKENDS="$JSON_BACKENDS{\"backend\":\"$b\",\"available\":true,\"version\":\"$(json_escape "$_version")\",\"status\":\"$_status\",\"properties\":\"$(json_escape "$_props")\",\"detail\":\"$(json_escape "$_detail")\"},"
    log "  $b  $_status  $_detail"
    if [ "$_status" = "BOUNDED_PASS" ]; then
        log "  note: BOUNDED_PASS means no violation within the unwind bound; it is not a proof."
    fi
    record "$_status"
done

# Unavailable requested backends are reported explicitly in the JSON report.
for b in $REQUESTED; do
    case " $AVAIL_LIST " in
        *" $b "*) continue ;;
    esac
    if [ "$b" = "esbmc" ]; then _env="ESBMC_BIN"; else _env="FRAMAC_BIN"; fi
    add_unavailable "$b" "$b unavailable: tool not on PATH (set $_env) or no adapter integrated"
done
JSON_BACKENDS=${JSON_BACKENDS%,}

if [ "$REQUIRE_MISSING" = "1" ]; then
    log "error: --require set and $MISSING requested backend(s) are unavailable"
    finish 3
fi
finish "$WORST_EXIT"
