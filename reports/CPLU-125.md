# CPLU-125 — ownership/lifetime CFG audit (StaticBoundsCheck.cpp)

Head: `482403a6cdad5e1658c4e5d228a24051e91f1b16` (`develop`; the brief's
`9c15a758d` had moved when I fetched, so all work is based on `482403a6`).
Build: clean Release configure (`cmake -S . -B build -DCMAKE_BUILD_TYPE=Release`)
then `nice -n 10 cmake --build build --target c+ --parallel 2` (exit 0).

## Outcome

Fixed three confirmed defect families and corrected one false README:

1. **Stale `realloc` reads in declaration initializers (High).**
   `ProvenanceAnalysis::handleDecl` evaluated pointer/integer initializers
   with stale checks disabled, so a read-only use of a pointer superseded by
   `realloc` was accepted while a write was rejected.
   Minimal reproducer:
   ```c
   #include <stdlib.h>
   int main(void){ int *p=malloc(4); if(!p) return 1; int *q=realloc(p,8);
     if(q){ int x=p[0]; (void)x; free(q); } return 0; }
   ```
   Before (exact command): `./build/c+ check --strict /tmp/r_ifq_read.cp`
   → exit **0**, `check: ... ok` (DEFAULT was also exit 0).
   Root cause: `compiler/Analysis/ProvenanceAnalysis.cpp:705` and `:739`
   called `evalExpr(vd->getInit(), false)`; the `check` flag controls
   `checkStale`, so only declaration-initializer reads slipped through.
   Fix: commit **e03ae578** — evaluate initializers with checking enabled.
   After: exit **1**, `[CPLUS-PROVENANCE] stale pointer: ... superseded by realloc`.
   Positive controls (all exit 0 under `--strict`):
   `realloc_checked_ok.cp`, `realloc_null_branch_ok.cp`,
   `realloc_null_return_ok.cp` (`T *q = realloc(p, n); if (!q) return;`) and
   `realloc_fail_branch_read_ok.cp` (old pointer read only on the failure path).

2. **Ownership leaks across early-return, loop, switch and goto paths (Medium/High).**
   The CFG walker killed ownership facts at `switch`/`goto`/`break`/`continue`,
   lost may-liveness when a joined path released an allocation, and never
   upgraded `possible memory leak` to an error under STRICT.
   Minimal reproducers:
   - `tests/compiler/ownership_lifetime/cases/leak_possible_early.cp`:
     before `check --strict` exit 0 with only an advisory note; after exit **1**
     `[CPLUS-SAFECC] possible memory leak`.
   - `leak_possible_break.cp` / `leak_possible_continue.cp` (new):
     before `check --strict` exit 0 with no diagnostic; after exit **1**
     `possible memory leak`.
   - `leak_switch_skip.cp`: before `check --strict` exit 0 `ok`; after exit
     **1** `possible memory leak`.
   - `leak_goto_skip.cp`: before exit 1 only from the unrelated `goto` cleanup
     warning (no leak diagnostic); after exit **1** with both `possible memory
     leak` and the cleanup-bypass warning.
   Root cause: `compiler/Sema/StaticBoundsCheck.cpp` `analyzeFlowRange`
   (old lines ~7791–7815) treated switch/goto/break/continue as opaque kills;
   `flowJoinFact` kept only must-`own` (Conflict) without a may-live bit;
   `reportFlowPossibleLeak` only called `noteAt`; the pass had no strict flag.
   Fix: commits **72d7fd88** (mayLive, STRICT error, loop break/continue,
   conditional release, strict plumbing in StaticBoundsCheck.h/Driver.cpp) and
   **bf5dfd95** (switch-arm walking with fallthrough/break states, goto/label
   edges, joined exits). Source locations after the fix:
   `compiler/Sema/StaticBoundsCheck.cpp:7577` (`reportFlowPossibleLeak`),
   `:7598` (`analyzeFlowRange`), `:7932` (goto), `:7948` (switch),
   `:8045`/`:8056` (break/continue), `:8257` (`checkCfgDataflow`).
   Regression tests: new cases `leak_possible_break.cp`,
   `leak_possible_continue.cp`, `leak_conditional_release.cp`,
   `leak_loop_release_ok.cp`; assertions updated in
   `tests/compiler/ownership_lifetime/run_suite.py` and
   `tests/compiler/safety_audit_reproducers/run_audit.py`.

3. **README conflict (Documentation defect).**
   `tests/compiler/ownership_lifetime/README.md` was telling the truth on
   HEAD: `realloc` supersession was already FIXED (write/release rejected), and
   the conditional early-return leak produced a `possible memory leak` note.
   `tests/compiler/fuzz/README.md:157-160` falsely claimed both conditional
   leaks and `q = realloc(p, ...); return *p;` pass the strict check without
   diagnosis; `q = realloc(...); return *p;` is in fact rejected with
   `[CPLUS-PROVENANCE] stale pointer` / `[CPLUS-LIFETIME] use-after-free`.
   Fixed the fuzz README (commit **bf5dfd95**) and updated both ownership
   README rows plus the audit README/runner for the stricter leak behavior.

4. **RAII cleanup verification — no defect found.**
   `tests/compiler/raii_cleanup/run_suite.py`: **50 cases, 0 failures** both
   before and after (exit 0). The suite covers early return, shadowing,
   loop/continue cleanup, `switch` break arm, explicit drops, moves, and
   exception unwinding/cleanup paths. Additional manual checks:
   - loop `break`: destructor ran before exit (`D1 D2 END\n`);
   - switch fallthrough: destructor ran per arm (`D1 D2 END\n`);
   - `goto` with a live owner: `--strict` rejects with
     `'goto' bypasses C+ cleanup` (exit 1);
   - throw over a live owner and explicit drop-before-throw are rejected/accepted
     as pinned by the suite.

### Verification counts (after fixes)

| Command | Result |
|---|---|
| `nice -n 10 env CPLUS_BIN=$PWD/build/c+ python3 tests/compiler/ownership_lifetime/run_suite.py` | **94 passed / 0 failed**, exit 0 (baseline 86/0) |
| `nice -n 10 env CPLUS_BIN=$PWD/build/c+ python3 tests/compiler/raii_cleanup/run_suite.py` | **50 cases, 0 failures**, exit 0 (baseline 50/0) |
| `nice -n 10 env CPLUS_BIN=$PWD/build/c+ python3 tests/compiler/safety_audit_reproducers/run_audit.py` | **18 passed / 0 failed**, exit 0 |
| `nice -n 10 env CPLUS_BIN=$PWD/build/c+ sh tests/run_tests.sh` | **343 passed, 0 failed, 0 gaps**, exit 0 |
| `ctest --test-dir build -R 'cplus_fuzz_corpus|cplus_semantic_corpus|cplus_strict_rules'` | **3/3 passed**, exit 0 |
| `nice -n 10 python3 tests/compiler/fuzz/sanitizer_fuzz.py --cases 4 --strict` | **4 runtime + 2 thread passed, 0 failed**; ASan and TSan negative controls DETECTED; MSan UNSUPPORTED on arm64 macOS (exit 0) |

No C ABI/layout changes; only compiler-side token/AST analysis and tests were
touched.

### Remaining limitations / out-of-scope dependency

- Valid switch-arm releases currently trip pre-existing false positives in
  `compiler/Sema/AstSafetyCheck.cpp` and `ProvenanceAnalysis.cpp` (`[CPLUS-OWNER]
  double free` / `[CPLUS-PROVENANCE] double release`) because those AST walks
  visit switch arms sequentially. `AstSafetyCheck.cpp` is owned by another
  agent, so I did not edit it; a switch positive control is therefore not in
  this suite.
- The token-level CFG is conservative through unknown calls and goto into
  deeply nested blocks; `goto` always carries the RAII cleanup-bypass warning,
  so a valid goto cleanup still fails the default warnings-as-errors policy.
- Destructors are still not run during exception propagation (existing
  documented limit); no ABI or runtime change is attempted here.

## PR

https://github.com/haseeb-heaven/c-plus/pull/470 — `agent/safety-audit-2-cfg`
→ `develop`; commits `e03ae578`, `72d7fd88`, `bf5dfd95`. Opened with `gh` as
`haseeb-heaven` (the GitHub App does not cover this repo) and intentionally
not merged.

## Needs

Nothing blocking. PR review/merge is with the Captain/owner. Because commit
`bf5dfd95` also edits `StaticBoundsCheck.cpp` and the ownership/audit READMEs
that PR #465 touched, review the overlap with PR #465 before merging either.

## Cost

Clean configure ~2.5 s; clean compiler build ~83 s; full compiler suite
~235 s; ownership suite ~9 s; RAII suite ~16–18 s; sanitizer fuzz ~58 s.
Scratch reproducers live under `/tmp/leak*.cp`, `/tmp/r_*.cp`, and build logs
under `/tmp/cplus_build*.log`.

## Lesson

A `check=false` flag meant to suppress diagnostics while collecting facts can
also suppress stale-pointer checks for read-only expressions; declaration
initializers are not "just facts". Similarly, a must-fact join silently
drops leaks on the path that did not release — adding a may-live bit is
cheaper and more honest than trying to infer it from `Conflict`. Pinned
positive controls are essential: they caught the pre-existing switch-arm false
positives that no negative-only test would have reported.
