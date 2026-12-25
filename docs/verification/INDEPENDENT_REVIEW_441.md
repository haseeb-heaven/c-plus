# Independent verification review — issue #441 / PR #443

**Initial review decision: BLOCK** (head `eaa789d2`).
**Re-review decision: BLOCK** (head `fc9bcf72` — all initial blocking
findings are resolved; one new blocking runner defect remains, see
"Re-review" at the end).
**Final re-review decision: SIGN-OFF** (head `8509e9c6` — B4 fixed, all 23
required gates PASS on CI, report artifact produced; see "Final re-review" at
the end).

- Date: 2026-12-25 (initial review), 2026-12-25 (re-review, final re-review)
- Reviewer: Independent verification reviewer (issue #441 Phase 3.7), a separate
  sub-agent on a separate worktree (`jam_01MANYATW99C49XVC4793DSK2T`). I did not
  author any commit in the reviewed diff and did not modify
  `agent/continuous-safety-verification`.
- Branch reviewed: `agent/continuous-safety-verification` (PR #443, base
  `develop`), head commit
  `eaa789d2ea497ec9aa54479017780fe64417317f` (commits `bf16b152`, `1c458704`,
  `eaa789d2`); `origin/develop` at the time of review: `0def4f62`.
- Diff: 24 files, +2407 / -5 vs `origin/develop`.
- Machine: Haseeb's MacBook Pro, macOS arm64, Homebrew LLVM/Clang 23.1.8;
  CI evidence: GitHub Actions run `51738634754` (`safety-gates`, ubuntu-24.04,
  merge commit `dde2b6958e60a9e69aa02fcbc9ab07fa5a31554d`).

**Reviewer independence.** This review was performed adversarially: I
re-derived every claim from the code and from machine state, rebuilt `c+`,
re-ran the targeted compiler suites, reproduced failures with fresh commands,
and read the live CI run and its artifacts rather than trusting the PR body.

## Commands run (exact, with exit codes)

| Command | Exit | Result |
| --- | --- | --- |
| `git fetch origin agent/continuous-safety-verification && git checkout -B agent/independent-review-441 FETCH_HEAD` | 0 | HEAD `eaa789d2ea497ec9aa54479017780fe64417317f` |
| `python3 tests/safety_qualification/check_ci_policy.py` | 0 | 10 workflows inspected, 51 action refs (**0 SHA-pinned, 51 tag-only** advisory warnings), no write-all / continue-on-error / mutable refs |
| `python3 tests/safety_qualification/check_verification_fixtures.py` | 0 | 15 properties, 9 ESBMC rows, 24 Frama-C rows; PASS (static completeness only) |
| `cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DLLVM_DIR=/opt/homebrew/opt/llvm/lib/cmake/llvm -DClang_DIR=/opt/homebrew/opt/llvm/lib/cmake/clang` | 0 | configured |
| `nice -n 10 cmake --build build --target c+ --parallel 2` | 0 | all 22 steps, c+ linked |
| `CPLUS_BIN=$PWD/build/c+ python3 tests/compiler/ownership_lifetime/run_suite.py` | 0 | **83 passed / 0 failed**; `escape_out_indirect_array_{default,strict}` both PASS with rc=1 |
| `CPLUS_BIN=$PWD/build/c+ python3 tests/compiler/strict_rules/run_strict_rules.py` | 0 | 20 rules VERIFIED, 40 fixtures PASS, 0 timeouts, 0 FP / 0 FN |
| `nice -n 10 python3 tests/safety_qualification/run_injected_defects.py --only safety_bypass` | 0 | 1/1 caught: `strict-fail-closed` rc=1; source restored and compiler rebuilt |
| `ls build/safe/libcplus_safecrt.a build/libc/libcplus_hardened.a` | 1 | both archives missing after building only `c+` |
| `CPLUS_BIN=$PWD/build/c+ sh tests/conformance/run_conformance.sh` | 1 | 0 matched / 12 mismatched; `case_1.build.log`: `no such file or directory: 'build/safe/libcplus_safecrt.a'` |
| `./build/c+ check ~/.capy/work/rev441/dyn_slot.cp` and `... --strict` | 0 / 0 | dynamic-index array-slot escape **accepted** in both modes |
| `gh run view 51738634754 --repo haseeb-heaven/c-plus` | 0 | conclusion **failure**; qualification job failed on `strict-adversarial` and `conformance-c`; injected-defects job passed |

## Blocking findings

### B1. `conformance-c` cannot pass in the new `safety-gates.yml` workflow (workflow defect, reproduced)

CI run `51738634754`: the `qualification` job failed; gate `conformance-c`
reported **FAIL (11.5 s), 0 matched / 12 mismatched**, every C case
`compile_reject`.

Root cause: `tests/conformance/run_conformance.sh:145` links the checked-in
static archives

```
CLIBS="build/safe/libcplus_safecrt.a build/libc/libcplus_hardened.a -lm -pthread"
```

but `.github/workflows/safety-gates.yml` only runs

```
cmake --build build --target c+ cplus_frontend_fuzz cplus_typechecker_fuzz --parallel 2
```

and the ASan harness build. Neither `build/safe/libcplus_safecrt.a` nor
`build/libc/libcplus_hardened.a` is produced by those targets, so the gate is
guaranteed to fail in CI.

Reproduced on this device with a fresh configure and `c+`-only build: both
archives were absent, running the conformance gate exited 1 with 0 matched /
12 mismatched, and `build/conformance/case_1.build.log` contains:

```
clang: error: no such file or directory: 'build/safe/libcplus_safecrt.a'
clang: error: no such file or directory: 'build/libc/libcplus_hardened.a'
```

Required fix: build the prerequisite runtime/safecrt/hardened library targets
in the `safety-gates.yml` qualification job before running
`run_qualification.py`, then re-run the workflow to green.

### B2. `strict-adversarial` is red in CI as well, not just on macOS

CI `strict-adversarial` log: `cases: 18 total, 13 PASS, 5 FAIL, 0 timeouts;
mutations (must reject): 9; near-misses (must accept): 9; false positives: 5;
false negatives: 0`. The PR body says the gate "remains required and fails
closed; CI runs the pinned ubuntu-24.04 toolchain", implying CI would resolve
the local Homebrew-LLVM false positive. The actual CI result is the same FAIL
(5 false positives), so the failure is not limited to macOS 23.1.8.

Because `strict-adversarial` is a required gate, the PR's own fail-closed
qualification contract is red on CI. Either fix the root cause (`#407`
uninitialized-`pthread_t` false positive) rather than weakening/silencing it,
or state explicitly that the required gate is expected red with a tracked
issue until fixed; the PR cannot claim a passing safety gate now.

### B3. PR body and documentation conflict with the actual CI evidence

The PR body lists `conformance-c` among passing gates and says ESBMC/Frama-C
and `strict-adversarial` are resolved/authoritative on CI. The actual
`safety-gates` run for this exact head concluded **failure** with two required
gates failing. Claims and evidence must agree before sign-off.

## Non-blocking findings

- **N1 — coverage matrix overstates leak coverage.**
  `tests/safety_qualification/coverage_matrix.json` marks
  `control_flow.joins` (`conditional leak on early return/loop exit`) as
  `PASS`, while `tests/compiler/ownership_lifetime/run_suite.py:152-160`
  classifies those cases `PARTIAL` (`possible memory leak` advisory note,
  `check` exits 0). A `PASS` status for a property that is only noted, not
  rejected, overstates the evidence; reclassify or add a distinct
  partial/advisory status.
- **N2 — README misdescribes the dynamic-index gap.**
  `tests/compiler/ownership_lifetime/README.md` says "dynamic-index slots remain
  abstracted conservatively". I reproduced
  `static void leak(int **out){int local=5; int *slot[2]; int i=0; slot[i]=&local; *out=slot[i];}`:
  `build/c+ check` and `check --strict` both exit 0 (accepted). That is an
  untracked unsoundness, not conservative rejection. Reword to say the #441
  fix tracks constant-index slots only and dynamic-index slots remain an
  accepted known gap (and add a pinned suite case for it).
- **N3 — `fuzz-smoke` tolerates a missing sanitized harness.**
  `tests/compiler/fuzz/run_ci.sh` prints `UNSUPPORTED` and keeps `rc=0` when
  `SAN_FUZZ_BIN` is absent, so the gate records PASS with a skipped sub-check.
  The PR discloses this in the coverage note and builds the ASan harness in CI,
  but it is inconsistent with the blanket wording "unsupported ... never
  converted into a pass"; consider failing the gate when the CI-built harness
  is missing or marking `fuzz.frontend` as partial.
- **N4 — doc inaccuracy.** `docs/SAFETY_QUALIFICATION.md` Phase 1 table says
  `sanitizer-probes` runs `tools/verify_toolchain.sh`; the gate actually wraps
  it in `tests/safety_qualification/gate_sanitizers.sh` (which maps an
  unsupported sanitizer to exit 4 → `UNSUPPORTED`).
- **N5 — coverage matrix ownership.escape note** should say "constant-index
  local array slot" and reference the dynamic-index limitation from N2.

## Verified positives (not blocking)

- **Fail-closed runner contract holds at the runner level.**
  `run_qualification.py`: only `rc == 0` is `PASS` (line 200); a timeout is
  `FAIL` (line 216); a declared missing tool is `UNAVAILABLE` (line 183);
  explicit `unavailable_exit_codes`/`unsupported_exit_codes` map to
  `UNAVAILABLE`/`UNSUPPORTED` (lines 202-207); any required gate that is not
  `PASS` makes the runner exit 1 (lines 467-473). `gates.json` marks
  `strict-adversarial`, `conformance-c`, `verification-esbmc` and
  `verification-frama-c` all `required: true`, so none of them can be
  silently skipped.
- **No existing test, assertion or workflow capability weakened.**
  The diff vs `origin/develop` modifies only
  `tests/compiler/ownership_lifetime/run_suite.py` (the pinned `UNSUPPORTED`
  expectation for `escape_out_indirect_array` becomes two assertions expecting
  rejection in DEFAULT and STRICT — strengthened), its README, workflow
  `permissions: contents: read` additions, and new files. No
  `continue-on-error`, `if: false`, `|| true`, `--legacy-c` or `--no-werror`
  weakening appears in the new workflows; `check_ci_policy.py` enforces and
  passes this.
- **Compiler fix works for its stated scope.** `escape_out_indirect_array.cp`
  is rejected (rc=1, `address of local escapes through out-parameter`) in both
  modes, and the ownership suite is 83/0 locally.
- **Strict rules suite** is 20 rules VERIFIED / 40 fixtures PASS / 0 FP / 0 FN
  locally.
- **Injected defects are not vacuous**: `safety_bypass` is caught
  (`strict-fail-closed` rc=1); the CI injected-defect job also passed.
- **Negative fixtures**: all 15 properties map to existing fixtures with
  expected `falsified`/`rejected` statuses and a distinct status vocabulary
  (`verified`, `falsified`, `rejected`, `unsupported`).
- **Workflow security**: new workflows declare least-privilege
  `permissions: contents: read`; the 51 action refs are all tag-only and are
  correctly reported as advisory, not claimed SHA-pinned.
- **CI actually ran the verification backends**: `verification-esbmc` and
  `verification-frama-c` PASSED in CI (distinct from local `UNAVAILABLE`), and
  `abi-interop` PASSED (12 suites, 39 interop checks). These were observed in
  the CI artifacts, not re-run on this device.

## Caveat

Even when the gates pass, they are evidence for the listed subsystems and
targets only. They are **not** proof of complete memory safety, nor of
production readiness; known gaps (unsupported goto/switch leak analysis,
borrow read/write overlap, cross-TU stale handle after address reuse,
dynamic-index array slots, Windows/32-bit/big-endian/WASI ABI) remain
explicitly untested or unsupported.

## Decision

**BLOCK.** The implementation is directionally sound and the fail-closed runner
contract itself checks out, but the PR cannot be signed off while its own new
required CI gate is red (B1 workflow cannot build the conformance prerequisites;
B2 `strict-adversarial` fails in CI too) and while the PR body claims evidence
that contradicts the actual CI run (B3). Re-review is required after:
1. `safety-gates.yml` builds the archives `conformance-c` links and the
   qualification job is green;
2. `strict-adversarial` is either fixed at the root cause or explicitly
   documented as a tracked red gate without being called passing;
3. the coverage-matrix/README overstatements (N1, N2, N5) are corrected.

**Caveat restated: passing tests are not proof of complete memory safety.**

---

# Re-review — updated head `fc9bcf72`

- Updated head: `fc9bcf72161b5eb60de1e84b4879f4cabe9c211f` on
  `agent/continuous-safety-verification`, adding `431a93dd` and `fc9bcf72` on
  top of the initially reviewed `eaa789d2`. `origin/develop` still `0def4f62`.
- Fix diff reviewed (`git diff eaa789d2..fc9bcf72`): 13 files, +226 / -69; no
  compiler source changed (the `AstSafetyCheck.cpp` fix is identical to the
  initially reviewed version).
- CI evidence: new `safety-gates` run `51747653797` for this head
  (ubuntu-24.04, PR event); the earlier run `51738634754` was for `eaa789d2`.

## Re-review commands (exact, with exit codes)

| Command | Exit | Result |
| --- | --- | --- |
| `git fetch origin agent/continuous-safety-verification develop && git checkout -B agent/independent-review-441 FETCH_HEAD` | 0 | HEAD `fc9bcf72` |
| `CPLUS_BIN=$PWD/build/c+ python3 tests/compiler/ownership_lifetime/run_suite.py` | 0 | **85 passed / 0 failed**; `escape_out_dynamic_array_{default,strict}` pinned `[UNSUPPORTED]` rc=0 |
| `CPLUS_BIN=$PWD/build/c+ python3 tests/compiler/strict_rules/run_adversarial.py` | 0 | 18 total, **18 PASS**, 0 FAIL, 0 FP / 0 FN |
| `CPLUS_BIN=$PWD/build/c+ python3 tests/compiler/strict_rules/run_strict_rules.py` | 0 | 20 rules VERIFIED, 40 fixtures PASS, 0 FP / 0 FN |
| `nice -n 10 sh scripts/build_safecrt.sh` / `nice -n 10 sh tests/libc/build_libc.sh` | 0 / 0 | both archives produced |
| `CPLUS_BIN=$PWD/build/c+ sh tests/conformance/run_conformance.sh` | 0 | **12 matched / 0 mismatched** after the workflow's prerequisite builds |
| `sh tests/safety_qualification/gate_fuzz.sh` (harnesses not built) | 4 | `UNSUPPORTED: required fuzz harness not built` |
| `python3 tests/safety_qualification/run_qualification.py --only fuzz-smoke --report-dir /tmp/rev441b_report` | 1 | `fuzz-smoke=UNSUPPORTED`, `FAIL-CLOSED: 1 required gate(s) not PASS` |
| `python3 tests/safety_qualification/check_ci_policy.py` | 0 | CI policy PASS (51 tag-only advisory warnings) |
| `gh run view 51747653797 --repo haseeb-heaven/c-plus` | 0 | conclusion **failure**: qualification job failed after all 23 gates PASS |
| `gh run view 51747653797 --repo haseeb-heaven/c-plus --log-failed` | 0 | runner traceback: `AttributeError: 'list' object has no attribute 'get'` at `run_qualification.py:238` |

## Initial blocking findings — resolved

- **B1 (`conformance-c`) — resolved.** `safety-gates.yml` now runs
  `sh scripts/build_safecrt.sh` and `sh tests/libc/build_libc.sh` before the
  qualification step. Locally reproducing the workflow sequence produced both
  archives and `conformance-c` exited 0 (12 matched / 0 mismatched), and CI
  run `51747653797` records `conformance-c PASS (10.2s)`.
- **B2 (`strict-adversarial`) — resolved.** The five near-miss fixtures now
  check the `pthread_create` return value (`if (pthread_create(...) != 0)
  return 1;`); the strict rule and compiler were not changed. Local run 18/18
  PASS (0 FP / 0 FN) and CI run `51747653797` records
  `strict-adversarial PASS (1.232s)`. Changing the positive fixtures is
  legitimate here (the previous fixtures joined an output that was
  uninitialized on failure) and does not weaken the rule.
- **B3 (PR body evidence mismatch) — partially resolved.** The PR body is to
  be updated by the author after sign-off (per the re-review request). The
  documentation/coverage fixes are present; the PR body itself still claims
  evidence that must be corrected before merge.

## Non-blocking findings — addressed

- **N1:** `control_flow.joins` is now `UNSUPPORTED` in
  `coverage_matrix.json`, with the partial/advisory note.
- **N2 / N5:** `escape_out_dynamic_array.cp` is committed and pinned
  `[UNSUPPORTED]` (accepted rc=0 in both modes); README now states the fix is
  constant-index only and dynamic-index slots remain accepted/pinned.
- **N3:** `gate_fuzz.sh` exits 4 (→ `UNSUPPORTED`, fail closed) when any of the
  three harnesses, including the ASan frontend, is missing; verified locally
  (runner recorded `fuzz-smoke=UNSUPPORTED` and exited 1). CI builds the ASan
  harness and its `fuzz-smoke` gate PASSed.
- **N4:** `docs/SAFETY_QUALIFICATION.md` now names `gate_sanitizers.sh`.
- Gates table unchanged: all 23 gates remain `required: true`; the only
  semantic change is `fuzz-smoke` using `gate_fuzz.sh` with
  `unsupported_exit_codes: [4]` (fail closed).

## New blocking finding

### B4 (new). The qualification runner crashes while writing the report when the ESBMC/Frama-C report is a JSON array

CI run `51747653797` shows **all 23 selected required gates PASS** (including
`conformance-c`, `strict-adversarial`, `api-security`, `verification-esbmc`,
`verification-frama-c`, `fuzz-smoke`), and then the qualification job fails
with exit 1:

```
File ".../tests/safety_qualification/run_qualification.py", line 412, in main
  "esbmc": read_verification_backend(ctx["report_dir"], "esbmc-report.json"),
File ".../tests/safety_qualification/run_qualification.py", line 238, in read_verification_backend
  rows = data.get("rows") or data.get("cases") or []
AttributeError: 'list' object has no attribute 'get'
```

`tests/verification/run_esbmc.sh` (and `run_frama_c.sh`) write their `--json`
report as a top-level JSON array (`[ {...}, ... ]`), but
`read_verification_backend()` unconditionally treats the parsed document as a
dict. The crash occurs **after** every gate has passed, so it is deterministic
in CI whenever the verification backends run and pass: the job fails, and the
`safety-report.json` / `safety-report.md` artifacts are never written. The
same code path existed in the earlier run, but the new run isolates it as the
sole remaining failure because every gate now passes.

Required fix: make `read_verification_backend()` accept both list and dict
report shapes (e.g. `rows = data if isinstance(data, list) else
data.get("rows") or data.get("cases") or []`), re-run the `safety-gates`
workflow until the qualification job is green, and confirm
`build/safety-qualification/safety-report.json` is produced and uploaded.

## Remaining notes

- The `safety-gates` workflow is still red (`failure`) on the updated head
  even though every gate passed, because of B4. The fail-closed semantics are
  correct (red is safer than green), but the deliverable (report + green
  qualification job) is not met.
- PR body still needs the final accurate evidence update after B4 is fixed
  and CI is green.
- **Passing tests remain evidence for the listed subsystems/targets only —
  not proof of complete memory safety or production readiness.**

## Re-review decision

**BLOCK.** Initial blockers B1/B2 are fixed and verified locally and in CI;
the coverage-matrix and fuzz-gate fixes are correct. The remaining blocker is
B4: the runner crashes after all gates PASS because it cannot parse the
array-shaped verification reports, leaving the required `safety-gates` job red
and the report unproduced. Re-review after landing the `read_verification_backend`
fix and a fresh green `safety-gates` run (with uploaded `safety-report.json`).

---

# Final re-review — head `8509e9c6`

- Head reviewed: `8509e9c646effd27b08c16748e9a04aeb463bc8d` on
  `agent/continuous-safety-verification`, adding one commit (`8509e9c6`) on top
  of `fc9bcf72`. The only code change is in
  `tests/safety_qualification/run_qualification.py` (+8 / -1); compiler and
  gates are unchanged from the previously verified head.
- CI run: `51753253223` (`safety-gates`, PR event, head `8509e9c6`).

## Commands run (exact, with exit codes)

| Command | Exit | Result |
| --- | --- | --- |
| `git fetch origin agent/continuous-safety-verification && git checkout -B agent/independent-review-441 FETCH_HEAD` | 0 | HEAD `8509e9c6` |
| `git diff fc9bcf72..FETCH_HEAD` | 0 | single change in `read_verification_backend`: accepts `list` and `dict` (`rows`/`cases`/`results`), skips non-dict rows |
| synthetic-episode test: `run_qualification.py --only verification-fixtures --report-dir /tmp/rev441c` with list-shaped `esbmc-report.json` (2 falsified rows) and dict-shaped `frama-c-report.json` (`rows`: 1 verified, 1 unsupported) | 0 | `PASS=1`; `safety-report.json` written; backend counts parsed: ESBMC `{"falsified": 2}`, Frama-C `{"unsupported": 1, "verified": 1}` |
| `gh run view 51753253223 --repo haseeb-heaven/c-plus` | 0 | `conclusion: success`; both jobs completed; artifact `safety-qualification-8548bb9b...` (38,286 bytes) uploaded |
| CI log summary for run `51753253223` | 0 | `summary: PASS=23, FAIL=0, UNSUPPORTED=0, NOT_TESTED=0, UNAVAILABLE=0, INFRA_ERROR=0` and `all selected required gates PASS` |

## B4 — resolved

The `read_verification_backend()` fix handles both list-shaped (ESBMC /
Frama-C) and dict-shaped verification JSON. I exercised the runner end-to-end
with a list-shaped ESBMC JSON and a dict-shaped Frama-C JSON: it exited 0,
produced `safety-report.json`, and recorded the verification backend counts
without the previous `AttributeError`. CI run `51753253223` is **green** for
`8509e9c6`: 23/23 required gates PASS, qualification job success, both report
artifacts uploaded, injected-defect job success.

## Remaining finding (documentation, non-blocking for the code)

- **PR body is still stale.** As fetched at 2026-12-25 09:42 UTC, the live
  PR #443 body still says `ownership-lifetime` 83/0, `strict-adversarial` FAIL
  with 5 false positives, and the sanitized ASan harness `UNSUPPORTED`. The
  verified state on `8509e9c6` is ownership 85/0 (dynamic cases pinned
  `UNSUPPORTED`), `strict-adversarial` 18/18 PASS, and the ASan harness built
  and required by `gate_fuzz.sh` (with CI `fuzz-smoke` PASS). The PR body must
  be refreshed to match the final evidence before merge; this does not affect
  code correctness or the green gate result.

## Final decision

**SIGN-OFF** for head `8509e9c646effd27b08c16748e9a04aeb463bc8d` (PR #443 vs
`develop`). All initial blockers (B1 `conformance-c`, B2 `strict-adversarial`,
B3 evidence mismatch) and the B4 report-writer crash are resolved and verified
by local reproduction and a green `safety-gates` CI run with 23/23 required
gates PASS and the report artifact uploaded. The only open item is refreshing
the PR body to the final evidence; do not merge with the stale body.

**Caveat: passing gates and a green CI run are evidence for the listed
subsystems and targets only — they are not proof of complete memory safety or
production readiness.**
