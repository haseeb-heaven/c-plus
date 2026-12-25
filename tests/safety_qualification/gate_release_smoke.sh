#!/bin/sh
# Release/install smoke gate (issue #441). Installs the built SDK into a clean
# prefix with no repository paths and runs tests/release_verify/run.sh against
# it. A failure is a gate failure; there is no fallback to the source tree.
set -u
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
cd "$ROOT" || exit 2
PREFIX=$(mktemp -d "${TMPDIR:-/tmp}/cplus-gate-sdk.XXXXXX") || exit 2
trap 'rm -rf "$PREFIX"' EXIT HUP INT TERM
nice -n 10 cmake --build build --target c+ cplus_runtime --parallel 2 || exit 1
cmake --install build --prefix "$PREFIX" || exit 1
sh tests/release_verify/run.sh "$PREFIX"
