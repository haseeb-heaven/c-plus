#!/bin/sh
# Fast regression gate for the investigation fixtures. Runs the native
# compiler check, the local CLI build/run and the strict check; the WebAssembly
# backend is covered by run_investigation.py (it needs the browser bundle).
set -u
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
CPLUS=${CPLUS_BIN:-"$ROOT/build/c+"}
OUT="$ROOT/tests/out/investigation"
mkdir -p "$OUT"

if [ ! -x "$CPLUS" ]; then
  echo "investigation: FAIL compiler not found at $CPLUS" >&2
  exit 1
fi
if ! command -v python3 >/dev/null 2>&1; then
  echo "investigation: FAIL python3 is required" >&2
  exit 1
fi

if CPLUS_BIN="$CPLUS" python3 "$ROOT/tests/investigation/run_investigation.py" \
    --skip-wasm --out "$OUT/report.json" >"$OUT/run.log" 2>&1; then
  echo "investigation regression: PASS"
else
  cat "$OUT/run.log" >&2
  echo "investigation regression: FAIL"
  exit 1
fi
