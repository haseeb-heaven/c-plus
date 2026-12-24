#!/bin/sh
# Build and run the OpenGL capability probe (tests/examples/gl_probe.m).
# Prints exactly one GL_PROBE line. Exit 0: an OpenGL 3.2 core context can be
# created on this host. Exit 1: unavailable, with the reason on that line.
set -u

HERE=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd) || exit 1
if [ "${CPLUS_GL_PROBE_FORCE:-}" = "unavailable" ]; then
    echo "GL_PROBE unavailable reason=forced-by-CPLUS_GL_PROBE_FORCE"
    exit 1
fi
SRC="$HERE/gl_probe.m"
if [ ! -f "$SRC" ]; then
    echo "GL_PROBE unavailable reason=missing-probe-source path=$SRC"
    exit 1
fi

case "$(uname -s)" in
    Darwin) ;;
    *)
        echo "GL_PROBE unavailable reason=probe-not-implemented-for-$(uname -s)"
        exit 1
        ;;
esac

CC_BIN=${CC:-}
if [ -z "$CC_BIN" ]; then
    for candidate in /usr/bin/clang /usr/bin/cc; do
        if [ -x "$candidate" ]; then CC_BIN=$candidate; break; fi
    done
fi
if [ -z "$CC_BIN" ] || ! command -v "$CC_BIN" >/dev/null 2>&1; then
    echo "GL_PROBE unavailable reason=no-c-compiler"
    exit 1
fi

WORK=$(mktemp -d "${TMPDIR:-/tmp}/cplus-gl-probe.XXXXXX") || {
    echo "GL_PROBE unavailable reason=mktemp-failed"
    exit 1
}
trap 'rm -rf "$WORK"' EXIT HUP INT TERM

if ! "$CC_BIN" -x objective-c "$SRC" -o "$WORK/gl_probe" \
        -framework Cocoa -framework OpenGL >"$WORK/build.log" 2>&1; then
    echo "GL_PROBE unavailable reason=probe-build-failed"
    sed -n '1,5p' "$WORK/build.log"
    exit 1
fi

if "$WORK/gl_probe" >"$WORK/out" 2>&1; then
    cat "$WORK/out"
    exit 0
fi
if [ -s "$WORK/out" ]; then
    cat "$WORK/out"
else
    echo "GL_PROBE unavailable reason=probe-failed"
fi
exit 1
