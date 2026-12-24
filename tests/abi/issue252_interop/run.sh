#!/bin/sh
# Issue #252 C/C++/C+ interoperability regression lab.
#
# Builds four REAL translation units with three different compilers:
#   /usr/bin/clang    -> ordinary C side      (structs, sum, call chain)
#   /usr/bin/clang++  -> ordinary C++ side    (real class, extern "C" exports)
#   ./build/c+        -> C+ side, --strict    (no unverified FFI operations)
#   /usr/bin/clang    -> plain C driver       (compares all three views)
# Links them into ONE executable and checks layout parity, by-value calling
# convention parity and a mixed C -> C++ -> C+ -> C call chain.  It then audits
# exported symbol names and proves that unsafe FFI code is REJECTED while the
# provably safe boundary is accepted.
#
# No source inspection, no `|| true` masking, bounded timeouts, no warning or
# test suppression.  Ownership: writes ONLY under tests/abi/issue252_interop/.
set -u

export PATH=/usr/bin:/bin
if [ -x /usr/bin/clang ]; then export CPLUS_CLANG=/usr/bin/clang; else export CPLUS_CLANG=$(command -v clang || command -v cc); fi
if [ -x /usr/bin/clang ]; then CC=/usr/bin/clang; else CC=$(command -v clang 2>/dev/null || command -v cc 2>/dev/null || echo /usr/bin/clang); fi
CXX=/usr/bin/clang++
if [ -x /usr/bin/nm ]; then NM=/usr/bin/nm; else NM=$(command -v nm 2>/dev/null || command -v llvm-nm 2>/dev/null || echo /usr/bin/nm); fi
# Portable `defined symbols only`: `nm -gU` is the macOS spelling and GNU nm
# rejects -U; fall back to --defined-only on a host that does not accept it.
if [ -z "${_cplus_nm_flags:-}" ]; then
    if "$NM" -gU /dev/null >/dev/null 2>&1; then _cplus_nm_flags="-gU";
    else _cplus_nm_flags="--defined-only"; fi
    export _cplus_nm_flags
fi

if [ -x /usr/bin/timeout ]; then TIMEOUT=/usr/bin/timeout; else TIMEOUT=$(command -v timeout 2>/dev/null || command -v gtimeout 2>/dev/null || echo /usr/bin/timeout); fi

# run_tmo <seconds> <command...>: bound a command when a timeout tool exists.
# macOS ships none, and the callers' commands terminate on their own.
run_tmo() {
    _secs=$1
    shift
    if [ -n "${TIMEOUT:-}" ] && command -v "$TIMEOUT" >/dev/null 2>&1; then
        "$TIMEOUT" "$_secs" "$@"
    else
        "$@"
    fi
}
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/../../.." && pwd)
LAB=tests/abi/issue252_interop
OUT=$ROOT/$LAB/artifacts
CASES=$ROOT/$LAB
CPLUS=${CPLUS_BIN:-$ROOT/build/c+}
RUNTIME=$ROOT/build/libcplus_runtime.a

# $TIMEOUT is optional: macOS ships no timeout, and the helper below runs
# the command unbounded when it is absent.
for tool in "$CC" "$CXX" "$NM"; do
    if ! command -v "$tool" >/dev/null 2>&1; then
        printf 'PREREQUISITE MISSING: %s\n' "$tool"
        exit 2
    fi
done
if [ ! -x "$CPLUS" ]; then
    printf 'PREREQUISITE MISSING: %s (build c+ first)\n' "$CPLUS"
    exit 2
fi
if [ ! -f "$RUNTIME" ]; then
    printf 'PREREQUISITE MISSING: %s\n' "$RUNTIME"
    exit 2
fi

cd "$ROOT" || exit 2
mkdir -p "$OUT"
# Never let a stale artifact turn a failed build into a passing run.
rm -f "$OUT/i252_c.o" "$OUT/i252_cpp.o" "$OUT/i252_cp.o" \
      "$OUT/i252_driver.o" "$OUT/i252_app" "$OUT/driver.stdout" \
      "$OUT/driver.stderr" "$OUT/nm_i252_c.txt" "$OUT/nm_i252_cpp.txt" \
      "$OUT/nm_i252_cp.txt" "$OUT"/step_*.log

LOG=$OUT/results.log
: > "$LOG"
PASS=0
FAIL=0
LAST_RC=0

log() { printf '%s\n' "$*" >> "$LOG"; }
pass() {
    PASS=$((PASS + 1))
    printf 'PASS %s\n' "$1"
    log "PASS $1"
}
fail() {
    FAIL=$((FAIL + 1))
    printf 'FAIL %s (%s)\n' "$1" "$2"
    log "FAIL $1 ($2)"
}
section() {
    log "SECTION $1"
    printf -- '--- %s ---\n' "$1"
}

log '=== Issue #252 C/C++/C+ interoperability regression ==='
log "date_utc=$(date -u '+%Y-%m-%dT%H:%M:%SZ')"
log "arch=$(uname -m) os=$(uname -s)"
log "PATH=$PATH CPLUS_CLANG=$CPLUS_CLANG CPLUS_BIN=$CPLUS"
log '--- clang --version ---'
"$CC" --version >> "$LOG" 2>&1
log '--- clang++ --version ---'
"$CXX" --version >> "$LOG" 2>&1
log '--- c+ --version ---'
"$CPLUS" --version >> "$LOG" 2>&1
log '====================================================='

# step <label> <stdout-file|-> <stderr-file|-> <timeout> <command...>
step() {
    label=$1
    out=$2
    err=$3
    tmo=$4
    shift 4
    log "CMD[$label] timeout=${tmo}s: $*"
    if [ "$out" = "-" ]; then
        run_tmo "$tmo" "$@" >> "$LOG" 2>&1
    else
        run_tmo "$tmo" "$@" > "$out" 2> "$err"
    fi
    LAST_RC=$?
    log "RC[$label]=$LAST_RC"
    if [ "$LAST_RC" -eq 0 ]; then
        pass "$label"
    else
        fail "$label" "rc=$LAST_RC"
        if [ "$out" != "-" ] && [ -s "$err" ]; then
            sed 's/^/  /' "$err" >> "$LOG"
        fi
    fi
}

# check_line <label> <file> <fixed-string>
check_line() {
    label=$1
    file=$2
    needle=$3
    log "CHECK[$label]: grep -F '$needle' $file"
    if grep -Fq "$needle" "$file"; then
        pass "$label"
    else
        fail "$label" "line missing"
        log "MISSING in $file: $needle"
    fi
}

# check_absent <label> <file> <fixed-string>
check_absent() {
    label=$1
    file=$2
    needle=$3
    log "CHECK[$label]: '$needle' must be absent in $file"
    if grep -Fq "$needle" "$file"; then
        fail "$label" "unexpected match"
    else
        pass "$label"
    fi
}

# check_absent_re <label> <file> <extended-regexp>
check_absent_re() {
    label=$1
    file=$2
    needle=$3
    log "CHECK[$label]: grep -Eq '$needle' $file must be false"
    if grep -Eq "$needle" "$file"; then
        fail "$label" "unexpected match"
    else
        pass "$label"
    fi
}

# check_present_re <label> <file> <regex>: the Mach-O nm prints ` T _name`
# and GNU nm prints ` T name`, so callers match the optional leading `_`.
check_present_re() {
    label=$1
    file=$2
    needle=$3
    log "CHECK[$label]: grep -Eq '$needle' $file must be true"
    if grep -Eq "$needle" "$file"; then
        pass "$label"
    else
        fail "$label" "expected line missing"
        log "MISSING in $file: $needle"
    fi
}

# check_present <label> <file> <fixed-string>
check_present() {
    label=$1
    file=$2
    needle=$3
    log "CHECK[$label]: '$needle' must be present in $file"
    if grep -Fq "$needle" "$file"; then
        pass "$label"
    else
        fail "$label" "expected line missing"
        log "MISSING in $file: $needle"
    fi
}

# check_symbols <label> <nm-output> <expected-file>
check_symbols() {
    label=$1
    nmfile=$2
    symfile=$3
    while IFS= read -r sym; do
        case "$sym" in
            ''|'#'*) continue ;;
        esac
        # `_?` because GNU nm prints `T name` for an ELF symbol while the
        # Mach-O/BSD nm prints `T _name`; both are the same C export.
        log "CHECK[$label:$sym]: grep -Eq '^[0-9A-Fa-f]+ T _?${sym}$' $nmfile"
        if grep -Eq "^[0-9A-Fa-f]+ T _?${sym}$" "$nmfile"; then
            pass "$label:$sym"
        else
            fail "$label:$sym" "absent/renamed"
            log "MISSING SYMBOL $sym in $nmfile"
        fi
    done < "$symfile"
}

# reject_step <label> <expected-diagnostic> <command...>
# A negative test PASSES only if the compiler exits nonzero AND emits the
# exact expected C+ diagnostic.  Nothing is suppressed or treated as a skip.
reject_step() {
    label=$1
    needle=$2
    shift 2
    cap="$OUT/step_$label.log"
    log "CMD[$label] (must be REJECTED with '$needle') timeout=120s: $*"
    run_tmo 120 "$@" > "$cap" 2>&1
    LAST_RC=$?
    log "RC[$label]=$LAST_RC"
    if [ "$LAST_RC" -eq 0 ]; then
        fail "$label" "unexpectedly accepted"
    elif ! grep -Fq "$needle" "$cap"; then
        fail "$label" "missing diagnostic"
        log "MISSING in $cap: $needle"
    else
        pass "$label"
        log "DIAG[$label]: $(grep -F "$needle" "$cap" | head -1)"
    fi
}

# accept_step <label> <command...> -- safe boundary code must compile.
accept_step() {
    label=$1
    shift
    cap="$OUT/step_$label.log"
    log "CMD[$label] (must be ACCEPTED) timeout=120s: $*"
    run_tmo 120 "$@" > "$cap" 2>&1
    LAST_RC=$?
    log "RC[$label]=$LAST_RC"
    if [ "$LAST_RC" -eq 0 ]; then
        pass "$label"
    else
        fail "$label" "safe code rejected rc=$LAST_RC"
        sed 's/^/  /' "$cap" >> "$LOG"
    fi
}

INC="-I$ROOT/$LAB"

# ---------------------------------------------------------------------------
# 1. Three independent translation units, then one mixed-language executable.
# ---------------------------------------------------------------------------
section build_and_run
step C_compile - - 120 "$CC" -std=c11 -Wall -Wextra -pedantic \
    $INC -c "$LAB/issue252_interop_c.c" -o "$OUT/i252_c.o"
step CXX_compile - - 120 "$CXX" -std=c++17 -Wall -Wextra -pedantic -x c++ \
    $INC -c "$LAB/issue252_interop_cpp.cpp" -o "$OUT/i252_cpp.o"
step CPLUS_compile - - 180 "$CPLUS" --strict --sanitize=none \
    "$LAB/issue252_interop_cplus.cp" -c -o "$OUT/i252_cp.o" -- $INC
step DRIVER_compile - - 120 "$CC" -std=c11 -Wall -Wextra -pedantic \
    $INC -c "$LAB/issue252_interop_driver.c" -o "$OUT/i252_driver.o"
step mixed_TU_link - - 180 "$CXX" \
    "$OUT/i252_driver.o" "$OUT/i252_c.o" "$OUT/i252_cpp.o" "$OUT/i252_cp.o" \
    "$RUNTIME" -lm -pthread -o "$OUT/i252_app"
step driver_run "$OUT/driver.stdout" "$OUT/driver.stderr" 60 "$OUT/i252_app"
check_line driver_summary "$OUT/driver.stdout" \
    'issue252_interop: 15/15 checks match'

# ---------------------------------------------------------------------------
# 2. Layout/ABI parity and mixed-TU checks are emitted by the driver itself;
#    surface their section markers in the machine-readable transcript too.
# ---------------------------------------------------------------------------
section layout_parity
check_line layout_C_host "$OUT/driver.stdout" \
    'OK   layout: C matches host sizeof/offsetof'
check_line layout_CXX_host "$OUT/driver.stdout" \
    'OK   layout: C++ matches host sizeof/offsetof'
check_line layout_CPLUS_host "$OUT/driver.stdout" \
    'OK   layout: C+ matches host sizeof/offsetof'
check_line layout_C_CXX "$OUT/driver.stdout" 'OK   layout: C == C++'
check_line layout_C_CPLUS "$OUT/driver.stdout" 'OK   layout: C == C+'
check_line layout_CXX_CPLUS "$OUT/driver.stdout" 'OK   layout: C++ == C+'
check_line callconv_C "$OUT/driver.stdout" 'OK   callconv: C struct by value'
check_line callconv_CPLUS "$OUT/driver.stdout" 'OK   callconv: C+ struct by value'
check_line callconv_bytes "$OUT/driver.stdout" \
    'OK   callconv: C and C+ by-value results are byte-identical'

section mixed_tu
check_line chain_result "$OUT/driver.stdout" \
    'OK   mixedTU: C -> C++ -> C+ -> C chain result'
check_line chain_layout "$OUT/driver.stdout" \
    'OK   mixedTU: chain filled C layout view'
check_absent driver_no_fail "$OUT/driver.stdout" 'FAIL '

# ---------------------------------------------------------------------------
# 3. Exported symbol preservation: exact plain-C names, no mangling of the
#    boundary.  The C++ object must still contain a mangled C++ symbol, which
#    proves it really is a C++ TU while its FFI exports remain unmangled.
# ---------------------------------------------------------------------------
section symbol_preservation
step nm_C "$OUT/nm_i252_c.txt" - 60 "$NM" "$_cplus_nm_flags" "$OUT/i252_c.o"
step nm_CXX "$OUT/nm_i252_cpp.txt" - 60 "$NM" "$_cplus_nm_flags" "$OUT/i252_cpp.o"
step nm_CPLUS "$OUT/nm_i252_cp.txt" - 60 "$NM" "$_cplus_nm_flags" "$OUT/i252_cp.o"
check_symbols symbols_C "$OUT/nm_i252_c.txt" "$ROOT/$LAB/expected_symbols_c.txt"
check_symbols symbols_CXX "$OUT/nm_i252_cpp.txt" "$ROOT/$LAB/expected_symbols_cpp.txt"
check_symbols symbols_CPLUS "$OUT/nm_i252_cp.txt" "$ROOT/$LAB/expected_symbols_cplus.txt"
check_absent no_mangling_C "$OUT/nm_i252_c.txt" ' T __Z'
check_absent no_mangling_CPLUS "$OUT/nm_i252_cp.txt" ' T __Z'
check_present_re genuine_cxx_tu "$OUT/nm_i252_cpp.txt" ' T _?_Z20i252_cpp_impl_helperi'
check_absent_re no_mangled_boundary "$OUT/nm_i252_cpp.txt" ' T _?_Z.*i252_cpp_(layout|transform)'

# ---------------------------------------------------------------------------
# 4. Safe FFI boundary: unsafe pointer subscript and non-literal format string
#    must be REJECTED; the __builtin_memcpy / literal-format variant must pass.
# ---------------------------------------------------------------------------
section ffi_rejection
reject_step ffi_neg_pointer_subscript \
    '[CPLUS-FFI] pointer parameter' \
    "$CPLUS" -fsyntax-only --strict --sanitize=none "$CASES/cases/neg_pointer_subscript.cp"
reject_step ffi_neg_format_string \
    '[CPLUS-FFI] format string is not a string literal' \
    "$CPLUS" -fsyntax-only --strict --sanitize=none "$CASES/cases/neg_format_string.cp"
accept_step ffi_pos_safe_boundary \
    "$CPLUS" -fsyntax-only --strict --sanitize=none "$CASES/cases/pos_safe_boundary.cp"

# ---------------------------------------------------------------------------
printf 'issue252_interop: %d passed, %d failed\n' "$PASS" "$FAIL"
log "RESULT: issue252_interop: $PASS passed, $FAIL failed"
log "Full command/exit-code log: $LOG"
log "Driver stdout: $OUT/driver.stdout"
log "Driver stderr: $OUT/driver.stderr"
log "Symbols: $OUT/nm_i252_c.txt $OUT/nm_i252_cpp.txt $OUT/nm_i252_cp.txt"
if [ "$FAIL" -ne 0 ]; then
    exit 1
fi
exit 0
