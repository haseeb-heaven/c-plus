#!/bin/sh
# tool_paths.sh -- portable resolution of the external tools the ABI gates use.
#
# Several ABI gates hard-coded `/usr/bin/ar`, `/usr/bin/nm` and
# `/usr/bin/timeout`.  Only some of those live in /usr/bin on every host:
# Ubuntu's binutils install ar/nm under /usr/bin, but `timeout` comes from
# coreutils which may be elsewhere, and macOS ships no `timeout` at all.  A
# job that fell back to a non-existent path failed with exit 127 ("command not
# found"), which the gate then reported as an ABI regression.
#
# Source this file, then use $CPLUS_AR / $CPLUS_NM / $CPLUS_TIMEOUT.  Each is
# resolved on PATH and may be empty, so callers must decide how to behave when
# a tool is genuinely unavailable.  CPLUS_CC is resolved the same way.

cplus_resolve() {
    # cplus_resolve VAR candidate...  -> first candidate found on PATH, or ""
    _var=$1
    shift
    _found=
    for _cand in "$@"; do
        if command -v "$_cand" >/dev/null 2>&1; then
            _found=$(command -v "$_cand")
            break
        fi
    done
    eval "$_var=\$_found"
}

cplus_resolve CPLUS_CC      "${CPLUS_CLANG:-}" clang cc
cplus_resolve CPLUS_AR      ar llvm-ar gcc-ar
cplus_resolve CPLUS_NM      nm llvm-nm
cplus_resolve CPLUS_TIMEOUT timeout gtimeout
cplus_resolve CPLUS_CPLUS   "${CPLUS_BIN:-}" c+
