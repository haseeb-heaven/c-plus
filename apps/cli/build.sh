#!/bin/sh
# Build the C+ CLI ports into build/cli (override with CLI_BIN_DIR).
set -eu
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
CPLUS=${CPLUS_BIN:-"$ROOT/build/c+"}
OUT=${CLI_BIN_DIR:-"$ROOT/build/cli"}
if [ ! -x "$CPLUS" ]; then
    echo "build.sh: C+ compiler not found at $CPLUS (build it first: cmake --build build --target c+ --parallel 2)" >&2
    exit 1
fi
mkdir -p "$OUT"
for tool in bgrep bfd bdu; do
    nice -n 10 "$CPLUS" "$ROOT/apps/cli/$tool/$tool.cp" -o "$OUT/$tool"
done
echo "CLI_TOOLS built $OUT/bgrep $OUT/bfd $OUT/bdu"
