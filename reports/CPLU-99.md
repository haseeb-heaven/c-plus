# CPLU-99 — Issue #441 continuous fail-closed safety verification gates

## Outcome

Implemented issue #441 end to end on `agent/continuous-safety-verification`; PR
left open for review, issue #441 not merged or closed.

Delivered:
- **Track 1 (unsoundness found + fixed):** `slot[0] = &local; *out = slot[0];`
  escaped a frame-local through an out-parameter and was accepted in DEFAULT
  and STRICT. Fixed in `compiler/Sema/AstSafetyCheck.cpp` (constant-index slot
  tracking for frame-local arrays); ownership suite updated from pinned
  `UNSUPPORTED` to `FIXED`, 83 passed / 0 failed.
- **Fail-closed qualification system (Phases 0/1/4/5):**
  `tests/safety_qualification/` with `run_qualification.py` (distinct statuses
  PASS/FAIL/UNSUPPORTED/NOT_TESTED/UNAVAILABLE/INFRA_ERROR, exit 0 only for
  PASS, fail-closed), 23-gate `gates.json` reusing existing suites,
  path→gate `change_impact.json`, 48-entry machine-readable
  `coverage_matrix.json`, `check_ci_policy.py`, `check_verification_fixtures.py`,
  `run_injected_defects.py`, gate wrappers, and Phase 5 JSON/Markdown reports.
- **CI:** `.github/workflows/safety-gates.yml` (PR/push + injected-defect job)
  and `.github/workflows/safety-campaign.yml` (scheduled/manual longer
  deterministic fuzz campaign); least-privilege `permissions` added to
  `compiler.yml`, `libc-crt.yml`, `libc-portability.yml`.
- **Track 2 (ABI):** full 12-suite ABI gate (39 interop checks) passing; limits
  and NOT_TESTED target matrix documented in `docs/abi/ABI_LIMITS.md`.
- **Track 3 (fuzzing):** deterministic bounded PR smoke fuzz passing (3 seeds ×
  20 differential cases, 400 frontend iterations/target, 60 semantic + 40
  corpus cases, 10 mutations, sanitizer runtime 4/4 + thread 2/2); longer
  campaign scheduled; sanitized ASan frontend harness recorded `UNSUPPORTED`
  locally.
- **Phase 3:** verification negative fixtures mapped in
  `tests/verification/properties.json`; ESBMC/Frama-C statuses kept distinct
  and reported `UNAVAILABLE` on this macOS host (never PASS).
- **Injected defects:** 5/5 caught by real gates (compiler crash, safety-check
  bypass, wrong-code, ABI break, security regression).
- **Independent review:** independent review sub-agent (did not implement the
  change) returned BLOCK twice on real defects found (missing SafeCRT/libc
  archives for `conformance-c`, five invalid near-miss fixtures, and a report -
  builder crash on list-shaped verification JSON), then **SIGN-OFF** at head
  `8509e9c6`. Report: `docs/verification/INDEPENDENT_REVIEW_441.md` (commit
  `8ecaef21`, cherry-picked to the PR branch).

Local failures reported, not hidden: `strict-adversarial` FAIL on Homebrew
LLVM 23.1.8 (pre-existing uninitialized `pthread_t` false positive in 5
near-miss fixtures) and `api-security` FAIL on darwin (one Linux-sandbox test;
190/192 pass). Both gates stay required and fail closed.

## PR

- haseeb-heaven/c-plus#443 — base `develop`, head `agent/continuous-safety-verification`
  (commits `bf16b152`, `1c458704`, `eaa789d2`). Linked as "Part of #441"; PR is
  OPEN, not merged, issue not closed.

## Needs

- Coordinator review and merge decision for PR #443 (left open, not merged;
  issue #441 left open).
- CI confirmation already obtained: safety-gates run `51753253223` on
  `ubuntu-24.04` passed **23/23** required gates (`PASS=23`) and the
  injected-defect job passed; artifacts uploaded. Final doc-only head is
  `4875fb32`.
- Independent review sign-off obtained (SIGN-OFF at `8509e9c6`); report
  cherry-picked as `8ecaef21`.

## Cost

- Local machine time: ~2 hours wall (builds, 20+ gate runs, injected-defect
  rebuilds, 5/5 defect verification report).
- Cloud: one fresh small/medium sub-agent machine for the independent review.

## Lesson

- A required gate must be proven to fail on an injected defect; the first
  injections for safety-bypass and ABI-break were not caught because the chosen
  patch points were not on the exercised path. Moving the ABI break to the
  backend argument list and the bypass to the `checkAstSafety` call made the
  gates block them (5/5).
- Verification and skip statuses must be modelled explicitly in the gate
  runner; otherwise a missing verifier or host-specific skipped test silently
  reads as green.
