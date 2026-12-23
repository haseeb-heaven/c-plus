#!/bin/sh
# sdk_metadata.sh -- check that an installed tree is consumable by a
# third-party project: the package metadata exists, pkg-config and CMake both
# resolve it, and the CMake consumer example builds and runs through it.
#
#   sh tests/integration/sdk_metadata.sh <c+ binary> <build dir> <source root>
#
# Run by ctest as `sdk_integration`.  A missing pkg-config or CMake is reported
# as SKIP (exit 0 with a SKIP line), never as a pass.
set -eu

CPLUS_BIN=${1:?usage: sdk_metadata.sh <c+ binary> <build dir> <source root>}
BUILD_DIR=${2:?usage: sdk_metadata.sh <c+ binary> <build dir> <source root>}
ROOT=${3:?usage: sdk_metadata.sh <c+ binary> <build dir> <source root>}

WORK=$(mktemp -d "${TMPDIR:-/tmp}/cplus-sdk-test.XXXXXX")
trap 'rm -rf "$WORK"' EXIT HUP INT TERM

fail() { echo "FAIL: $*" >&2; exit 1; }

PREFIX="$WORK/prefix"
cmake --install "$BUILD_DIR" --prefix "$PREFIX" >/dev/null \
  || fail "cmake --install did not complete"

for f in bin/c+ include/cplus/cplus.h lib/libcplus_runtime.a \
         lib/pkgconfig/cplus.pc lib/cmake/cplus/cplus-config.cmake; do
  [ -e "$PREFIX/$f" ] || fail "installed tree is missing $f"
done
echo "PASS installed tree carries the package metadata"

VERSION=$(sed -n 's/^ *VERSION \([0-9][0-9.]*\).*/\1/p' "$ROOT/CMakeLists.txt" | head -1)
[ -n "$VERSION" ] || fail "cannot read VERSION from CMakeLists.txt"

if command -v pkg-config >/dev/null 2>&1; then
  PKG_CONFIG_PATH="$PREFIX/lib/pkgconfig" pkg-config --exists cplus \
    || fail "pkg-config cannot find cplus.pc"
  got=$(PKG_CONFIG_PATH="$PREFIX/lib/pkgconfig" pkg-config --modversion cplus)
  [ "$got" = "$VERSION" ] || fail "pkg-config version $got, expected $VERSION"
  driver=$(PKG_CONFIG_PATH="$PREFIX/lib/pkgconfig" \
           pkg-config --variable=cplus_driver cplus)
  [ -x "$driver" ] || fail "cplus_driver from pkg-config is not executable: $driver"

  cat >"$WORK/prog.c" <<'C'
#include "cplus/cplus.h"

int main(void) {
    void *p = cplus_alloc(sizeof(int));
    if (!p) return 1;
    cplus_release(p);
    return 0;
}
C
  cflags=$(PKG_CONFIG_PATH="$PREFIX/lib/pkgconfig" pkg-config --cflags cplus)
  libs=$(PKG_CONFIG_PATH="$PREFIX/lib/pkgconfig" pkg-config --libs cplus)
  # The flags are shell-escaped by pkg-config, so expand them through eval.
  ( cd "$WORK" && eval "${CC:-cc} $cflags prog.c $libs -o prog" ) \
    || fail "cc rejected the pkg-config flags"
  "$WORK/prog" || fail "program built from pkg-config flags failed to run"
  echo "PASS pkg-config metadata resolves and links ($VERSION)"
else
  echo "SKIP pkg-config is not installed"
fi

if command -v cmake >/dev/null 2>&1; then
  mkdir -p "$WORK/consumer"
  cp -R "$ROOT/examples/integration/cmake-consumer/CMakeLists.txt" \
        "$ROOT/examples/integration/cmake-consumer/src" "$WORK/consumer/"
  cmake -S "$WORK/consumer" -B "$WORK/consumer/build" \
        -DCMAKE_PREFIX_PATH="$PREFIX" >"$WORK/configure.log" 2>&1 \
    || { cat "$WORK/configure.log" >&2; fail "consumer example did not configure"; }
  cmake --build "$WORK/consumer/build" >"$WORK/build.log" 2>&1 \
    || { cat "$WORK/build.log" >&2; fail "consumer example did not build"; }
  out=$("$WORK/consumer/build/bin/hello") || fail "consumer example did not run"
  case $out in
    *"box=42"*) ;;
    *) fail "consumer example printed unexpected output: $out" ;;
  esac
  echo "PASS CMake consumer example builds and runs through the SDK"
else
  echo "SKIP cmake is not installed"
fi
