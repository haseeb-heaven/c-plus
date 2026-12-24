#!/bin/sh
# Build all six C+ CLI ports into build/app (override with CLI_BIN_DIR).
set -eu
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
CPLUS=${CPLUS_BIN:-"$ROOT/build/c+"}
OUT=${CLI_BIN_DIR:-"$ROOT/build/app"}
if [ ! -x "$CPLUS" ]; then
    echo "build.sh: C+ compiler not found at $CPLUS (build it first: cmake --build build --target c+ --parallel 2)" >&2
    exit 1
fi
mkdir -p "$OUT"
FLAGS="--release --default --no-werror --sanitize=none"
# shellcheck disable=SC2086
nice -n 10 "$CPLUS" "$ROOT/app/bawk/bawk.cp" $FLAGS -I"$ROOT" -l m -o "$OUT/bawk-rel"
# shellcheck disable=SC2086
nice -n 10 "$CPLUS" "$ROOT/app/bjq/bjq.cp" $FLAGS -I"$ROOT" -l m -o "$OUT/bjq-rel"
# shellcheck disable=SC2086
nice -n 10 "$CPLUS" "$ROOT/app/blood-tools/blood_tools.cp" $FLAGS \
    -I"$ROOT" -I"$ROOT/app/blood-tools" -o "$OUT/blood-tools-rel"
for tool in bgrep bfd bdu; do
    # shellcheck disable=SC2086
    nice -n 10 "$CPLUS" "$ROOT/app/$tool/$tool.cp" $FLAGS -I"$ROOT" -o "$OUT/$tool"
done
echo "CLI_TOOLS built $OUT/{bawk-rel,bjq-rel,blood-tools-rel,bgrep,bfd,bdu}"
