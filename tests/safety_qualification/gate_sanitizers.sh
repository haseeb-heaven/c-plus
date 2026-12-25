#!/bin/sh
# Sanitizer probe gate (issue #441). Runs tools/verify_toolchain.sh with the
# requested sanitizers and maps an explicitly unsupported sanitizer to exit 4
# so the qualification runner records UNSUPPORTED instead of PASS.
set -u
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
SANITIZERS=${SANITIZERS:-address,undefined}
CC=${CC:-clang}
OUT=$(CC="$CC" SANITIZERS="$SANITIZERS" sh "$ROOT/tools/verify_toolchain.sh" 2>&1)
rc=$?
printf '%s\n' "$OUT"
if [ "$rc" -ne 0 ]; then
  exit "$rc"
fi
if printf '%s\n' "$OUT" | grep -q 'UNSUPPORTED (skip=record)'; then
  echo "gate_sanitizers: at least one requested sanitizer is UNSUPPORTED on this target"
  exit 4
fi
echo "gate_sanitizers: all requested sanitizers supported and probed: $SANITIZERS"
exit 0
