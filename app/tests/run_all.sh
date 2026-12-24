#!/bin/sh
# Build all six C+ CLI ports and run every port test suite.
# Exits non-zero if any suite fails.
set -eu
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
CPLUS=${CPLUS_BIN:-"$ROOT/build/c+"}
BIN_DIR=${CLI_BIN_DIR:-"$ROOT/build/app"}
export CPLUS_BIN="$CPLUS"
export CLI_BIN_DIR="$BIN_DIR"
export BAWK_BIN="$BIN_DIR/bawk-rel"
export BJQ_BIN="$BIN_DIR/bjq-rel"
export BLOOD_TOOLS_BIN="$BIN_DIR/blood-tools-rel"

sh "$ROOT/app/build.sh"

status=0
run() {
    name=$1
    shift
    echo "=== $name"
    if ! "$@"; then
        echo "=== $name FAILED" >&2
        status=1
    fi
}

run "bgrep/bfd/bdu e2e" sh "$ROOT/app/tests/run_cli_tests.sh"
run "bawk" python3 "$ROOT/app/tests/bawk_test.py"
run "bjq" python3 "$ROOT/app/tests/bjq_test.py"
run "blood-tools" python3 "$ROOT/app/tests/blood_tools_test.py"

exit "$status"
