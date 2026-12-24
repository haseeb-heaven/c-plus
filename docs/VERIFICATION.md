# Verification (`c+ verify`, issue #285)

`c+ verify` is an opt-in orchestrator that hands a lowered C+ program to
independent verification backends and reports one explicit status per backend.
Nothing in the normal `c+ build` / `c+ run` / `c+ check` path links or runs a
verification tool, and the external tools remain optional development
dependencies.

```sh
c+ verify program.cp
c+ verify --backend esbmc program.cp
c+ verify --backend frama-c program.cp
c+ verify --backend all program.cp
c+ verify --runtime program.cp
c+ verify --report json program.cp
```

## Architecture

1. `c+ verify` (in `compiler/Main.cpp`) forwards its arguments to
   `tools/verify/cplus-verify.sh`, passing the path of the driver binary that
   was invoked.
2. The orchestrator discovers the requested backends (`esbmc`, `frama-c`) on
   `PATH` or through `ESBMC_BIN` / `FRAMAC_BIN`, and requires both the tool
   and its adapter script under `tools/verify/backends/`.
3. The source is lowered with `c+ build -c --emit-c` (safe mode, or
   `--legacy-c` for plain C). `#line` directives keep diagnostics and
   counterexamples anchored to the original `.cp` source.
4. Each available backend adapter runs over the lowered C plus
   `tests/verification/model/cplus_runtime_model.c` and prints one JSON status
   line. The orchestrator collects the statuses, prints the human result (or
   the JSON report), and exits with a code derived from the worst status.

The orchestrator never treats a missing backend as a pass: a run with no
installed backend exits `3` and reports `UNAVAILABLE`.

## Statuses

| Status | Meaning |
| --- | --- |
| `PROVEN` | Formally established under the assumptions the backend documents. Never produced by a bounded model check or an abstract interpreter. |
| `PASS` | Analysis completed with no violation in its stated scope. |
| `BOUNDED_PASS` | No violation found within the unwind bound. **Not a proof** and silent about longer executions. |
| `FAIL` | A counterexample or property violation was reported. |
| `UNKNOWN` | Inconclusive: time limit, or the bound cut a loop short. |
| `UNSUPPORTED` | The backend cannot represent the construct or the requested mode (for example `--runtime` on ESBMC). |
| `ERROR` | Verification infrastructure failed. Not a verdict on the code. |
| `UNAVAILABLE` | The requested backend tool or its adapter is not installed. |
| `REJECTED` | `c+` itself refused to lower the source. |

## Exit codes

| Code | Meaning |
| --- | --- |
| 0 | Every available backend reported `PASS`, `BOUNDED_PASS` or `PROVEN`. |
| 1 | A backend reported `FAIL`. |
| 2 | Usage error, or `c+` rejected the input (`REJECTED`). |
| 3 | No requested backend is available; always used with `--require` when any requested backend is missing. |
| 4 | A backend reported `ERROR`. |
| 5 | Inconclusive: a backend reported `UNKNOWN` or `UNSUPPORTED`. |

## JSON report

`--report json` writes one JSON object to stdout (human output moves to
stderr):

```json
{"schema":"cplus.verify/1","source":"program.cp","mode":"safe","runtime":false,"unwind":12,"lowered":true,
 "backends":[{"backend":"esbmc","available":true,"version":"ESBMC version 8.9.0 64-bit aarch64 macos","status":"BOUNDED_PASS","properties":"0/11","detail":"no violation at unwind 12 (not a proof)"},
             {"backend":"frama-c","available":false,"version":"","status":"UNAVAILABLE","properties":"-","detail":"frama-c unavailable: tool not on PATH (set FRAMAC_BIN) or no adapter integrated"}],
 "summary":{"status":"BOUNDED_PASS","exit_code":0}}
```

## Backends

| Backend | Tool | State |
| --- | --- | --- |
| `esbmc` | ESBMC 8.9.0 (`esbmc-macos.zip` / `esbmc-linux.zip` from the v8.9.0 release) | Adapter integrated in `tools/verify/backends/esbmc.sh`; verified on macOS arm64 against the corpus in `tests/verification/`. |
| `frama-c` | Frama-C (Eva) | **NOT AVAILABLE in this environment.** No Homebrew formula and no opam here. A Nix build of Frama-C 29.0 (Copper) was fetched; it is an x86_64-darwin build and on this arm64 Mac only `-version` returns — `-eva` and `-help` hang under Rosetta, so no analysis ran and **no Frama-C adapter is shipped**. `c+ verify --backend frama-c` reports `UNAVAILABLE` and exits 3. A future adapter belongs at `tools/verify/backends/frama-c.sh`. |

For ESBMC, `BOUNDED_PASS` is verified at the configured `--unwind` bound. It
is reported as `BOUNDED_PASS` everywhere, never as `PROVEN`, and the note is
printed next to it in the human output.

### ESBMC assumptions

- The model `tests/verification/model/cplus_runtime_model.c` asserts exactly
  the abort conditions of the C+ runtime entry points that `--emit-c` leaves
  as `extern`. An unmodelled entry point is reported `UNSUPPORTED` before any
  verdict is read.
- `--force-malloc-success` is passed: ESBMC otherwise refutes safe heap code.
- An unwinding-assertion failure is reported `UNKNOWN`, never `FAIL`.

## `--runtime`

`--runtime` requests runtime verification (E-ACSL). The ESBMC adapter has no
instrumentation mode and reports `UNSUPPORTED` for that flag; no runtime
instrumentation is generated or silently skipped.

## What is verified vs. not

- Verified in this repository: the orchestrator's status mapping, JSON report
  shape, exit codes and discovery (`tests/verification/verify_cli_test.sh`
  with stub tools), and the ESBMC bounded runs over the
  `tests/verification/cases/manifest.txt` corpus (`tests/verification/run_esbmc.sh`).
- Frama-C backend: **NOT AVAILABLE in this environment**, with no adapter
  shipped and Eva/WP/E-ACSL, ACSL translation, and runtime instrumentation all
  unimplemented. A green `c+ verify` run is evidence from the external tool
  about the lowered program, not a proof of the correctness of the C+
  compiler.
