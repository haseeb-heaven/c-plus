# C+ compiler investigation fixtures and report

This directory is the reproducible evidence for the production-API
investigation (CPLU-59): the intermittent LCS failure, `[CPLUS-NONNULL]` on
linked structures, nullability/ownership documentation, advanced-language
coverage, safety probes and backend parity.

## Layout

- `manifest.json` – every case, its source file, expected behaviour, and any
  documented finding (false positive/negative, strict divergence).
- `cases/findings/` – LCS, linked list, BST, AVL, and `[CPLUS-NONNULL]` probes.
- `cases/language/` – templates, function pointers, nested aggregates, variadic
  functions, C11 atomics, allocation/reallocation, recursion, macros,
  multidimensional arrays, C11 initialisation/alignment.
- `cases/safety/` – null dereference, use-after-free, double free, bounds,
  integer overflow, stack exhaustion, allocation failure, bounded heap stress,
  strict-mode divergence and the sanitizer probe.
- `schema.json` – JSON Schema for `report.json`.
- `report.json` – generated machine-readable matrix (compiler git SHA attached).
- `findings.json` – structured conclusions for each investigation item.
- `production_probe.json` – low-volume probe against https://cplus-api.vercel.app.
- `run_investigation.py` – runs all four backends and writes `report.json`.
- `run_tests.sh` – fast native/strict/CLI regression gate (`--skip-wasm`).
- `backends/wasm_api.mjs`, `backends/wasm_batch.mjs` – local callers of the exact
  serverless handler (`api/_lib/handler.js`) and WebAssembly bundle.
- `backends/production_probe.py` – optional, polite production probe.

## Status vocabulary

`PASS` – matched the manifest expectation.
`FAIL` – ran, but disagreed with the expectation (a real parity defect or
compiler bug when not listed under a documented finding).
`UNSUPPORTED` – the backend has no such facility (for example no sanitizer or no
verification tool installed).
`UNKNOWN` – no verdict (analysis budget exhausted or timeout).
`INFRA_ERROR` – driver/tooling could not run (never counted as a pass).
`SKIPPED` – backend deliberately not run in this invocation.

## Reproduce

```sh
cmake --build build --target c+ --parallel 1
python3 tests/investigation/run_investigation.py --out tests/investigation/report.json
sh tests/investigation/run_tests.sh
```

`run_investigation.py --skip-wasm` excludes the WebAssembly backend; the full
run executes every case against the local WASM API handler (the same
`api/_lib/handler.js` the hosted deployment uses), `c+ -fsyntax-only --default`, the
local `c+`/run CLI and `c+ -fsyntax-only --strict`.

The `c+ verify` backend reports `UNAVAILABLE` (exit 3) because no ESBMC or
Frama-C tool is installed in this environment; each strict-pipeline detail
records that as `UNSUPPORTED`, never as a pass.
