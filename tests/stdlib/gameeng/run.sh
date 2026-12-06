#!/bin/sh
# stdlib/gameeng.hp suite: real headless game-engine app (apps/gameeng).
# Prints: TEST_GAMEENG <cases> <pass> <fail>.  Exit 0 == pass.
set -u
D=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
ROOT=$(CDPATH= cd -- "$D/../../.." && pwd)
cd "$ROOT" || exit 2
pass=0; fail=0; cases=0
# The app runner this suite drives was removed with the legacy applications
# (commit 8e8866ed); report a clean skip instead of a spurious failure.
if [ ! -f "apps/gameeng/run.sh" ]; then
    echo "TEST_GAMEENG 1 0 0 (skipped: apps/gameeng/run.sh absent)"
    exit 0
fi
cases=$((cases + 1))
timeout 900 sh apps/gameeng/run.sh >/dev/null 2>&1 && pass=$((pass + 1)) || fail=$((fail + 1))
echo "TEST_GAMEENG $cases $pass $fail"
[ "$fail" -eq 0 ]
