#!/bin/sh
# Platform profile for the precompiled-library lab.  Sourced by the lab
# scripts; never executed directly.  macOS values reproduce the original
# commands exactly, so the saved binaries stay byte-identical there.  Linux
# builds an ELF shared object with the binutils/coreutils equivalents.

_precomp_uname=$(uname -s)
case "$_precomp_uname" in
    Darwin)
        PRECOMP_PLATFORM=darwin
        PRECOMP_SHARED_LIB=libprecomp.dylib
        PRECOMP_COMPILE_PIC=
        PRECOMP_SHARED_FLAGS="-dynamiclib -install_name @rpath/libprecomp.dylib"
        PRECOMP_SHARED_CMD_DESC="-dynamiclib ..."
        PRECOMP_RPATH_FLAG="-Wl,-rpath,@loader_path"
        PRECOMP_SHASUM=/usr/bin/shasum
        PRECOMP_LINK_PROBE=/usr/bin/otool
        PRECOMP_LINK_PROBE_ARGS=-L
        PRECOMP_LINK_PROBE_LABEL="otool -L"
        PRECOMP_LINK_PROOF_WORD=dylib
        ;;
    Linux)
        PRECOMP_PLATFORM=linux
        PRECOMP_SHARED_LIB=libprecomp.so
        PRECOMP_COMPILE_PIC=-fPIC
        PRECOMP_SHARED_FLAGS="-shared -fPIC"
        PRECOMP_SHARED_CMD_DESC="-shared -fPIC ..."
        # Single-quoted so the linker (not this shell) sees $ORIGIN.
        PRECOMP_RPATH_FLAG='-Wl,-rpath,$ORIGIN'
        PRECOMP_SHASUM=/usr/bin/sha256sum
        PRECOMP_LINK_PROBE=/usr/bin/readelf
        PRECOMP_LINK_PROBE_ARGS=-d
        PRECOMP_LINK_PROBE_LABEL="readelf -d"
        PRECOMP_LINK_PROOF_WORD="shared library"
        ;;
    *)
        printf 'precompiled lab: unsupported platform: %s\n' "$_precomp_uname" >&2
        return 1 2>/dev/null || exit 2
        ;;
esac

precomp_sha256_line() {
    if [ "$PRECOMP_PLATFORM" = darwin ]; then
        "$PRECOMP_SHASUM" -a 256 "$1"
    else
        "$PRECOMP_SHASUM" "$1"
    fi
}

sha256_of() {
    if [ -f "$1" ]; then
        precomp_sha256_line "$1" | /usr/bin/awk '{print $1}'
    else
        printf 'MISSING'
    fi
}
