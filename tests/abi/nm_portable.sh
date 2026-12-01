#!/bin/sh
# nm_portable.sh -- define `cplus_nm_defined <file>` for the ABI gates.
#
# `nm -gU <file>` is the macOS spelling of "external, defined symbols only".
# GNU nm (Ubuntu) rejects `-U`: it is documented as "defined symbols only" on
# macOS, while GNU nm's equivalent is `--defined-only`.  Using -gU on Linux
# produced an empty/erroring symbol table, and the gates then reported every
# expected symbol as "absent/renamed".
#
# Source this file, then call cplus_nm_defined file > out.txt.  $CPLUS_NM must
# be set to the nm to use.

cplus_nm_defined() {
    _file=$1
    if [ -z "${CPLUS_NM:-}" ]; then
        echo "nm_portable: CPLUS_NM is not set" >&2
        return 1
    fi
    # Probe once per process: -U exists only on the BSD/llvm nm.
    if [ -z "${_cplus_nm_flags:-}" ]; then
        if "$CPLUS_NM" -gU /dev/null >/dev/null 2>&1 ||
           "$CPLUS_NM" -gU "$_file" >/dev/null 2>&1; then
            _cplus_nm_flags="-gU"
        else
            _cplus_nm_flags="--defined-only"
        fi
        export _cplus_nm_flags
    fi
    "$CPLUS_NM" "$_cplus_nm_flags" "$_file"
}
