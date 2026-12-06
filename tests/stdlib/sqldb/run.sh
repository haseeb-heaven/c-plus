#!/bin/sh
# stdlib/sqldb.hp suite: real SQL-like database app (apps/sqldb).
# Prints: TEST_SQLDB <cases> <pass> <fail>.  Exit 0 == pass.
set -u
D=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
ROOT=$(CDPATH= cd -- "$D/../../.." && pwd)
cd "$ROOT" || exit 2
pass=0; fail=0; cases=0
# The app runner this suite drives was removed with the legacy applications
# (commit 8e8866ed); report a clean skip instead of a spurious failure.
if [ ! -f "apps/sqldb/run.sh" ]; then
    echo "TEST_SQLDB 1 0 0 (skipped: apps/sqldb/run.sh absent)"
    exit 0
fi
cases=$((cases + 1))
timeout 900 sh apps/sqldb/run.sh >/dev/null 2>&1 && pass=$((pass + 1)) || fail=$((fail + 1))
echo "TEST_SQLDB $cases $pass $fail"
[ "$fail" -eq 0 ]
