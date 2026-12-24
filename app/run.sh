#!/bin/sh
# Build the three C+ CLI ports and run their end-to-end test suite.
set -eu
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
sh "$ROOT/app/build.sh"
exec sh "$ROOT/app/tests/run_cli_tests.sh"
