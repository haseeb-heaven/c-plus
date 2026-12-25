# Safety qualification gates (issue #441)

Continuous, fail-closed safety verification for C+ on `develop`. The system
extends the existing suites rather than duplicating them. The executable
contract lives in `tests/safety_qualification/`.

## Fail-closed model

`tests/safety_qualification/run_qualification.py` runs the gates declared in
`gates.json`, records each outcome as one of `PASS`, `FAIL`, `UNSUPPORTED`,
`NOT_TESTED`, `UNAVAILABLE` or `INFRA_ERROR`, and exits non-zero unless every
selected required gate is `PASS`.

- Only exit code `0` is `PASS`.
- A timeout is `FAIL`; a launcher failure is `INFRA_ERROR`.
- A declared tool missing from the host is `UNAVAILABLE`.
- Explicit unsupported/unavailable exit codes (for example `--require 1`
  verification scripts exit `3`, or the sanitizer wrapper exits `4`) are
  recorded as `UNAVAILABLE`/`UNSUPPORTED`.
- Skipped tests, unsupported sanitizers and missing verifiers never satisfy a
  required gate.

`--base <ref>` (or `--changed-files`) selects gates from
`change_impact.json`; `--all` runs everything. GitHub Actions runs the
selected gates on every pull request and push to `develop`/`alpha-version` in
`.github/workflows/safety-gates.yml`, uploads the report, and runs the
injected-defect job. `.github/workflows/safety-campaign.yml` runs the longer
scheduled/manual fuzz campaign.

## Phase 0 — Baseline and coverage matrix

Baseline recorded from `develop` (`d58720222`, later refreshed by the platform
to `0def4f62` which changes only README and `app/cedit`), clean working tree,
2026-12-25, host `macos-arm64` (Homebrew LLVM/Clang 23.1.8, cmake 4.5.1, ninja
1.13.2, Python 3.15.3, Node v26.15.1, rustc 1.100.1). Command:
`cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release` then
`nice -n 10 cmake --build build --target c+ --parallel 2`.

Baseline suite results on this host before this change:

| Suite | Command | Result |
| --- | --- | --- |
| spec conformance | `sh tests/spec_conformance/run_spec_conformance.sh` | PASS: 109 pass / 0 fail / 2 unsupported / 0 errors |
| core safety | `sh tests/core/run.sh` | PASS: 163 passed / 0 failed |
| strict rules | `python3 tests/compiler/strict_rules/run_strict_rules.py` | PASS: 20 rules verified, 40 fixtures, 0 FP / 0 FN |
| ownership/lifetime | `python3 tests/compiler/ownership_lifetime/run_suite.py` | PASS: 82 passed / 0 failed (F4 gap pinned UNSUPPORTED) |
| C ABI gate | `bash tests/compiler/abi_gate/run.sh` | PASS: 12 suites |
| CRT unit | `sh tests/crt/unit/run_unit_tests.sh` | PASS: 107 passed / 0 failed |
| libc+ | `sh tests/libc/run_libc_tests.sh` | PASS: 118 passed / 0 failed |
| full tests | `sh tests/run_tests.sh` | PASS on clean baseline (343 passed in the #407 record; see note) |
| strict adversarial | `python3 tests/compiler/strict_rules/run_adversarial.py` | **Initial FAIL exposed a fixture bug**: 5 near-miss fixtures ignored the `pthread_create` return value, which C+'s uninitialized-output contract correctly rejects. The fixtures now check the return value (`if (pthread_create(...) != 0) return 1;`) and the suite passes 18/18 (9 mutations rejected, 9 near-misses accepted, 0 FP / 0 FN). |

Note: the first local baseline run of `tests/run_tests.sh` counted 1 failure
because the ownership suite was edited before the compiler was rebuilt; after
the rebuild and the fix the CTest suite (`cplus_tests`) passed 7/7 including
`cplus_tests`.

The machine-readable matrix is `tests/safety_qualification/coverage_matrix.json`.
Each entry lists subsystem, property, target, status, evidence gate and known
gap. `NOT_TESTED` and `UNAVAILABLE` entries are explicit; nothing is inferred
across targets.

## Phase 1 — Mandatory gates

| Gate | What it runs |
| --- | --- |
| `core-safety` | `tests/core/run.sh` |
| `strict-fail-closed` | `tests/compiler/strict_rules/run_strict_rules.py` |
| `strict-adversarial` | `tests/compiler/strict_rules/run_adversarial.py` |
| `strict-mode-downgrade` | `tests/core/strict_mode.sh` |
| `ownership-lifetime` | `tests/compiler/ownership_lifetime/run_suite.py` |
| `provenance` | `tests/compiler/provenance/run_suite.py` |
| `safety-matrix` | `tests/compiler/safety_matrix/run_safety_matrix.py` |
| `conformance-spec` | `tests/spec_conformance/run_spec_conformance.sh` |
| `conformance-c` | `tests/conformance/run_conformance.sh` |
| `runtime-crt` | `tests/crt/unit/run_unit_tests.sh` |
| `runtime-libc` | `tests/libc/run_libc_tests.sh` |
| `abi-interop` | `tests/compiler/abi_gate/run.sh` |
| `generated-c` | `tests/compiler/source_preservation/run.py` |
| `compiler-ctest` | `ctest --test-dir build --output-on-failure` |
| `sanitizer-probes` | `gate_sanitizers.sh` wrapping `tools/verify_toolchain.sh` with `address,undefined`; unsupported maps to `UNSUPPORTED` |
| `fuzz-smoke` | `gate_fuzz.sh` requires all three harnesses (missing harness = `UNSUPPORTED`), then runs `tests/compiler/fuzz/run_ci.sh` with fixed seeds and bounded counts |
| `api-security` | `npm test` in `services/api` |
| `wasm-browser` | WASM compiler/sandbox tests and bundle provenance check |
| `ci-policy` | `check_ci_policy.py` |
| `verification-fixtures` | `check_verification_fixtures.py` |
| `verification-esbmc` | `tests/verification/run_esbmc.sh --require 1` |
| `verification-frama-c` | `tests/verification/run_frama_c.sh --require 1` |
| `release-smoke` | clean SDK install + `tests/release_verify/run.sh` |

The ABI/interop gate and its limits are documented in
[docs/abi/ABI_LIMITS.md](abi/ABI_LIMITS.md).

## Phase 2 — Adversarial testing and fuzzing

Reused existing infrastructure, with deterministic seeds and bounded PR
smoke runs via `gates.json` (`FUZZ_SEEDS=0x5EED1234 0xC0FFEE 0x1BADB002`,
reduced case counts). The scheduled campaign runs the same seeds with larger
counts and retains minimized artifacts.

- Lexer/parser/preprocessor/malformed recovery: `cplus_frontend_fuzz` targets
  `lexer`, `pipeline`, `pipeline-strict`, plus differential legacy-C fuzzing.
- AST/type checking, nullability, bounds, arithmetic, safety analysis:
  `cplus_typechecker_fuzz` and `semantic_fuzz.py` subsystems
  (`ast-safety`, `raii-ownership`, `nullability`, `static-bounds`,
  `exceptions`, `cross-tu`, `types`, `templates`, `optimizer`,
  `concurrency`).
- Lowering and generated C: frontend `pipeline` targets and `generated-c`
  source-preservation tests; diagnostics contract tests.
- Runtime allocators/libc: `tests/libc/fuzz_libc*.c`, CRT ASan/UBSan probes in
  `libc-crt.yml`, allocator attack/fault matrices.
- ABI/FFI boundary inputs: `tests/abi` interop and `tests/compiler/abi_gate`.
- API/WASM hostile inputs: `services/api/test/*` (validation, resource
  exhaustion, sandbox attacks, path traversal) and
  `website/tests/compiler-wasm-sandbox.test.mjs`.

No undefined-C behaviour is used as a differential oracle. Differential tests
compare supported C-compatible cases against the host compiler.

## Phase 3 — Independent verification and security assurance

- ESBMC and Frama-C scripts keep `PROVEN`/`PASS`/`BOUNDED_PASS`/`FAIL`/
  `UNKNOWN`/`UNSUPPORTED`/`UNAVAILABLE`/`ERROR` distinct
  (`tests/verification/README.md`). ESBMC bounded results are never reported
  as proofs; Frama-C Eva no-alarm is not an ACSL proof.
- Negative fixtures for every supported property live in
  `tests/verification/properties.json` (15 properties mapped to 9 ESBMC and
  24 Frama-C manifest rows) and are audited by `check_verification_fixtures.py`.
- Supply chain and CI hardening: `check_ci_policy.py` enforces least-privilege
  `permissions` blocks, disallows `write-all`, forbids `continue-on-error:
  true` and mutable action refs (`@main`), requires the capabilities recorded
  in `ci_required.json`, and rejects `|| true`/`--legacy-c`/`--no-werror`
  weakening in gate workflows. Action refs are inventoried; tag-only refs are
  reported as advisory supply-chain warnings rather than claimed SHA-pinned.
- Sandbox claims are tied to the runner: the Linux userns/mountns/netns/
  seccomp sandbox tests only run when the helper probe passes; on hosts
  without those OS controls the suite reports `UNSUPPORTED`/fails closed and
  is never counted as a pass. Process separation or resource limits alone are
  not claimed as a secure sandbox.
- Independent review: an independent review sub-agent that did not implement
  the change inspects the branch, reproduces critical checks and records its
  sign-off in `docs/verification/INDEPENDENT_REVIEW_441.md`.

## Phase 4 — Change-impact policy

`tests/safety_qualification/change_impact.json` maps changed paths to gates:

- `compiler/**` selects compiler, safety, conformance, lowering, fuzz,
  sanitizer, WASM and verification gates.
- `runtime/**`, `libc/**`, `stdlib/**`, shared `*.hp` headers, `CMakeLists.txt`,
  `cmake/**` and build scripts select all dependent gates (shared paths select
  every gate).
- `api/**`, `services/api/**`, `website/**`, `.github/workflows/**`, `tests/**`
  and `docs/**` select their specific gates; CI configuration changes select
  the full gate set and are checked for weakening by `ci-policy`.

Every PR selects gates from its changed files; the qualification runner
prints and records the selected gates and the change-impact matches. The
`injected-defects` job proves the gates are not vacuous (see below).

## Phase 5 — Reports and evidence

Each qualification run writes `build/safety-qualification/safety-report.json`
and `safety-report.md`. The JSON contains the commit SHA, branch, workflow run
URL, timestamp, host/target, tool versions, exact gate commands and exit codes,
per-status counts, fuzz seeds/limits/corpus digests/minimized artifacts,
verification backend statuses and assumptions, coverage-matrix deltas, known
gaps and artifact SHA-256 hashes plus log paths. Raw logs are preserved under
`logs/`.

## Injected defects

`tests/safety_qualification/run_injected_defects.py` injects, in a restored
worktree, each representative defect and runs the real gate:

| Defect | Injection | Gate expected to FAIL |
| --- | --- | --- |
| compiler crash | `__builtin_trap()` in `checkAstSafety` | `strict-fail-closed` |
| safety-check bypass | `checkAstSafety` call disabled in the driver | `strict-fail-closed` |
| wrong-code regression | static `.len` emits `extent + 1` | `conformance-spec` |
| ABI break | `-fpack-struct=1` added to backend arguments | `abi-interop` |
| security regression | API filename validation accepts path separators | `api-security` |

The script exits 0 only when every injected defect makes its gate fail. Local
run on `macos-arm64` caught 5/5 (compiler crash rc=1, safety bypass rc=1,
wrong-code rc=1, ABI break rc=1, security regression rc=1).

## Haseeb's three tracks (issue #441)

1. **Compiler unsoundness found and fixed.** `escape_out_indirect_array.cp`
   (`int *slot[1]; slot[0] = &local; *out = slot[0];`) was accepted in DEFAULT
   and STRICT despite escaping the address of a frame-local through an
   out-parameter. `AstSafetyCheck.cpp` now tracks constant-index slots of
   frame-local arrays holding local addresses; the case is rejected in both
   modes (`tests/compiler/ownership_lifetime`, 83 passed / 0 failed after the
   fix; previously 82 passed with the case pinned as UNSUPPORTED).
2. **ABI/Interop.** The full 12-suite ABI gate runs and passes on
   `macos-arm64` (12 suites, 39 interop checks); limits and the untested
   target matrix are documented in [docs/abi/ABI_LIMITS.md](abi/ABI_LIMITS.md).
3. **Adversarial testing.** Parser/typechecker/lowering/runtime fuzzing is
   wired into the deterministic PR smoke gate and the scheduled campaign;
   smoke run passed (3 seeds × 20 differential cases, 400 frontend iterations
   per target, semantic 60 + corpus 40 cases, 10 mutations, sanitizer runtime
   4/4 + thread 2/2, with the ASan frontend harness built and required by the
   gate wrapper).

## Limits and explicit gaps

- Passing gates are not a proof of complete memory safety or production
  readiness.
- `strict-adversarial` initially failed on both the local host and CI because
  five near-miss fixtures ignored the `pthread_create` return value; the
  compiler's uninitialized-output contract correctly rejected them. The
  fixtures were corrected to check the return value (the strict rule itself
  was not weakened) and the suite now passes 18/18.
- The local `macos-arm64` run records `api-security` as `FAIL` because one
  sandbox-attacks test expects a Linux sandbox and the server refuses to start
  sandboxed on darwin (190/192 tests pass). The gate stays required and fails
  closed; the Linux CI job runs the sandbox suites and passed in CI (see PR
  checks).
- ESBMC and Frama-C are `UNAVAILABLE` on the local macOS host (NOT a pass);
  CI installs pinned versions and keeps their statuses distinct.
- Targets other than those claimed in the coverage matrix (Windows runtime,
  32-bit/ILP32, big-endian, non-host calling conventions) are `NOT_TESTED`.
