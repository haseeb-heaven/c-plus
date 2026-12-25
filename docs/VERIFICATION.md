# Verification (`c+ verify`, issues #285 and #383)

`c+ verify` is an opt-in orchestrator that hands a lowered C+ program to
independent verification backends and reports one explicit status per backend.
Nothing in the normal `c+` / `c+ -fsyntax-only` path links or runs a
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
3. The source is lowered with `c+ -c --emit-c` (safe mode, or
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
| `PASS` | Analysis completed with no violation or alarm in its stated scope. Not an ACSL proof. |
| `BOUNDED_PASS` | No violation found within the unwind bound. **Not a proof** and silent about longer executions. |
| `FAIL` | A counterexample or backend alarm was reported. For Frama-C Eva this is an alarm about a *possible* runtime error, not a concrete counterexample. |
| `UNKNOWN` | Inconclusive: time limit, or the bound cut a loop short. |
| `UNSUPPORTED` | The backend cannot represent the construct or the requested mode (for example `--runtime` on either backend, or an unmodelled C+ runtime entry point). |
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
             {"backend":"frama-c","available":true,"version":"25.0-beta (Manganese)","status":"PASS","properties":"0 alarms","detail":"Eva finished with no runtime-error alarm in the analyzed scope (not an ACSL proof)"}],
 "summary":{"status":"BOUNDED_PASS","exit_code":0}}
```

## Backends

| Backend | Tool | State |
| --- | --- | --- |
| `esbmc` | ESBMC 8.9.0 (`esbmc-macos.zip` / `esbmc-linux.zip` from the v8.9.0 release) | Adapter integrated in `tools/verify/backends/esbmc.sh`; verified on macOS arm64 against the corpus in `tests/verification/`. |
| `frama-c` | Frama-C 25.0-beta (Manganese), Ubuntu 24.04 package `frama-c-base=20220511-manganese-5build7` | Eva adapter integrated in `tools/verify/backends/frama-c.sh`; verified on the `linux-x86-64-cplus` GitHub Actions runner against `tests/verification/framac_manifest.txt`. On macOS this machine has no Frama-C, so `c+ verify --backend frama-c` reports `UNAVAILABLE` and exits 3 there. |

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

### Frama-C assumptions and scope

The adapter runs:

```sh
frama-c -eva -eva-precision 4 -eva-no-alloc-returns-null -main main \
  <lowered.c> tests/verification/model/cplus_runtime_model.c
```

- **Only Eva is delivered.** The adapter maps Eva's analysis to one of:
  - `PASS` — Eva finished with `0 alarms generated by the analysis`;
  - `FAIL` — Eva raised at least one `[eva:alarm]` (a possible runtime error
    at the reported source location, not a counterexample);
  - `UNSUPPORTED` — Frama-C could not parse the lowered C, or a reachable C+
    runtime entry point has no model (`Neither code nor specification for
    function __cplus_*` / `cplus_*`);
  - `UNKNOWN` — the per-case time limit was reached;
  - `ERROR` — Frama-C infrastructure failed.
- `#line` directives in the lowered C are honored, so alarm locations name the
  original `.cp` file and line (or the model file when the alarm is in the
  modelled C+ runtime check).
- `-eva-no-alloc-returns-null` mirrors ESBMC's `--force-malloc-success`
  assumption: the corpus does not check `malloc` results.
- **WP is not delivered or claimed (decision recorded in
  `tests/verification/README.md`).** C+ has no ACSL contract syntax and the
  lowered C carries no function contracts, so there are no contracts to
  translate soundly into proof obligations. A sound WP path would first need a
  C+ contract surface, contract-preserving lowering over the C+ runtime checks
  and loop invariants; synthesising contracts from the lowered code would be
  tautological. The adapter does not invoke WP.
- **E-ACSL is not delivered or claimed.** `--runtime` reports `UNSUPPORTED`
  from the Frama-C adapter. The pinned Ubuntu 24.04 `frama-c-base` package
  ships no `e-acsl-gcc.sh` runtime driver and no runtime headers, and C+ has
  no source-level annotation mapping to instrument. The adapter never reports
  a runtime pass without instrumentation.
- **Limitations.** Eva is a sound abstract interpreter, so a `PASS` says it
  raised no alarm in the scope it analyzed: that is not an ACSL proof, not a
  proof of C+ compiler correctness, and not a whole-program memory-safety
  guarantee. Loops are analyzed by widening/automatic unrolling, not by a
  bounded search; a `FAIL` alarm can be a false positive. The model mirrors the
  lowered C+ runtime checks (array bounds, non-null, pointer formation, index
  guard, resource borrow, all checked integer/float helpers, and the size
  helpers). Exception lowering (`cplus_exception_*`), the live-allocation side
  table (`cplus_check_live` / `cplus_release`), logging/print/scan and the
  mutex/TLS wrappers remain unmodelled and produce `UNSUPPORTED` when
  reachable. The precise proof boundaries are listed in
  `tests/verification/README.md`; in short, Eva covers one translation unit
  with one `main`, checks callee pointer bounds only against the declared
  length, and its model says nothing about whether C+'s checks are the right
  checks.

#### Reproducing on CI

The `linux-x86-64-cplus` job in `.github/workflows/compiler.yml` installs the
pinned package and runs the corpus:

```sh
sudo apt-get update
sudo apt-get install -y frama-c-base=20220511-manganese-5build7
CPLUS_BIN="$PWD/build/c+" sh tests/verification/run_frama_c.sh --require 1 \
  --report frama-c-report.md --json frama-c-report.json
```

The JSON report records the tool version, command, per-row source and lowered
hashes, status and diagnostics, and is uploaded as the
`frama-c-verification-report` artifact.

## `--runtime`

`--runtime` requests runtime verification (E-ACSL). Neither adapter has an
implemented instrumentation mode: the ESBMC adapter reports `UNSUPPORTED`
because a bounded model checker has no runtime instrumentation, and the
Frama-C adapter reports `UNSUPPORTED` because the pinned package lacks the
E-ACSL runtime driver and C+ has no source annotation mapping. No runtime
instrumentation is generated or silently skipped.

## What is verified vs. not

- Verified in this repository: the orchestrator's status mapping, JSON report
  shape, exit codes and discovery (`tests/verification/verify_cli_test.sh`
  with stub tools, including the Frama-C adapter mapping), the ESBMC bounded
  runs over `tests/verification/cases/manifest.txt`
  (`tests/verification/run_esbmc.sh`), and the Frama-C Eva runs over
  `tests/verification/framac_manifest.txt`
  (`tests/verification/run_frama_c.sh`).
- Frama-C WP and E-ACSL: **not delivered**, explicitly scoped out above. A
  green `c+ verify` run is evidence from the external tool about the lowered
  program, not a proof of the correctness of the C+ compiler.

## Negative fixtures and the qualification gate (issue #441)

`tests/verification/properties.json` maps each supported verification
property to an intentional negative fixture and its expected status
(`falsified` or `rejected`). `tests/safety_qualification/check_verification_fixtures.py`
audits that every property has such a fixture and that both manifests use only
the distinct status vocabulary. The qualification runner records the
backend gate as `UNAVAILABLE` (never `PASS`) when the tool is missing; the
overall gate contract is documented in `docs/SAFETY_QUALIFICATION.md`.
