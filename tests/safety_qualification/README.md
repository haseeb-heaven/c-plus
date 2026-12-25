# Continuous fail-closed safety qualification (issue #441)

This directory owns the qualification gate runner, the change-impact policy,
the baseline coverage matrix, the CI policy audit and the injected-defect
verification. It **reuses** the existing suites (`tests/core`, `tests/compiler`,
`tests/abi`, `tests/crt`, `tests/libc`, `tests/verification`, `services/api`,
`website/tests`) instead of duplicating fixtures.

## Fail-closed contract

A gate is `PASS` only when its command exits `0`. Every other outcome is
recorded distinctly and never satisfies a required gate:

| Status | Meaning |
| --- | --- |
| `PASS` | the gate command ran and exited 0 |
| `FAIL` | non-zero exit, a timeout, or a missing required rejection |
| `UNSUPPORTED` | the gate reported the target/tool combination unsupported (explicit exit code) |
| `UNAVAILABLE` | a declared tool is missing or the backend returned its `--require 1` exit code |
| `NOT_TESTED` | an entry in the coverage matrix with no execution evidence |
| `INFRA_ERROR` | the gate could not be launched or the environment failed before a verdict |

The runner exits non-zero whenever a selected required gate is not `PASS`.
Skipped tests, unsupported sanitizers and missing verification tools are never
converted into a pass.

## Run

```sh
# all required gates (build/c+ must already be built)
python3 tests/safety_qualification/run_qualification.py --all

# a subset (used while iterating)
python3 tests/safety_qualification/run_qualification.py \
  --only strict-fail-closed,ownership-lifetime

# change-impact selection for a PR (maps paths -> gates from change_impact.json)
python3 tests/safety_qualification/run_qualification.py --base origin/develop

# audit only
python3 tests/safety_qualification/check_ci_policy.py
python3 tests/safety_qualification/check_verification_fixtures.py

# dry-run the gate table and change-impact rules
python3 tests/safety_qualification/run_qualification.py --list
```

Outputs (`build/safety-qualification/`): `safety-report.json` (Phase 5
machine-readable report), `safety-report.md`, and per-gate logs under `logs/`.

## Files

- `gates.json` — gate definitions (command, environment, timeout, required,
  explicit unavailable/unsupported exit codes).
- `change_impact.json` — path globs to gates; shared headers/build config
  select every gate.
- `coverage_matrix.json` — subsystem/property/target baseline with evidence
  gates and gap references.
- `check_ci_policy.py` — least-privilege permissions, action refs, no
  `continue-on-error`, required workflow capabilities, no weakening flags.
- `check_verification_fixtures.py` — every verification property has a
  negative fixture and the distinct status vocabulary is used.
- `run_injected_defects.py` — injects a compiler crash, a safety-check bypass,
  a wrong-code regression, an ABI break and a security regression and asserts
  the corresponding gate fails.
- `gate_sanitizers.sh`, `gate_wasm.sh`, `gate_release_smoke.sh` — gate
  wrappers for sanitizer probes, WASM/browser tests and clean-install smoke.

## Fuzzing

PR smoke fuzzing is deterministic and bounded (`tests/compiler/fuzz/run_ci.sh`
with fixed seeds and small case counts, overridden by `gates.json`).
`.github/workflows/safety-campaign.yml` runs the longer scheduled campaign with
the same seeds, more iterations and retained minimized artifacts.

## What this is not

Passing gates are evidence for the listed subsystems and targets only. The
coverage matrix records known gaps; no claim of complete memory safety or
production readiness is made here.
