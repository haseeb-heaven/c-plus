# Agent 1 — ownership and compiler safety audit (round 3, issue #407)

Base: develop `d6a34c16`. Build: `cmake -S . -B build -DCMAKE_BUILD_TYPE=Release`
then `nice -n 10 cmake --build build --target c+ --parallel 2`.

Baseline before changes: `tests/compiler/ownership_lifetime/run_suite.py` 62 passed / 0 failed.
After changes: 82 passed / 0 failed. Full `tests/run_tests.sh`: 343 passed / 0 failed.
ABI gate `tests/compiler/abi_gate/run.sh`: PASS (12 suites, rc 0).
Strict rules matrix `tests/compiler/strict_rules/run_strict_rules.py`: 20/20 rules
VERIFIED, 40/40 fixtures PASS, 0 false positives, 0 false negatives.
`--legacy-c` accepts every new negative case (rc 0), as documented.

## Outcome

Round-3 audit of the five assigned areas; two bounded compiler improvements
shipped, every remaining gap pinned by a reproducer and classified.

### 1. Memory-mediated escapes

| ID | Reproducer | Severity | Location | Expected / Observed | Classification |
| --- | --- | --- | --- | --- | --- |
| F1 | `int *q = &local; int *r = q; *out = r;` (`escape_out_two_step.cp`) | High | `compiler/Sema/AstSafetyCheck.cpp`, out-param escape check (now `resolveLocalAddress`) | Reject frame-local escape; formerly accepted in DEFAULT and STRICT | FIXED |
| F2 | `uintptr_t u = (uintptr_t)&local; *out = (int *)u;` (`escape_out_int_roundtrip.cp`) | High | same | Reject integer-laundered out-param escape; formerly accepted | FIXED |
| F3 | `s.p = &local; *out = s.p;` and union `u.p = &local; *out = u.p;` (`escape_out_field_read.cp`, `escape_out_union_field.cp`) | High | same | Reject local struct/union field read escape; formerly accepted | FIXED |
| F4 | `slot[0] = &local; *out = slot[0];` (`escape_out_indirect_array.cp`) | Medium | same | Accepted in both modes; needs memory dataflow | UNSUPPORTED-BY-DESIGN |
| F5 | Frame-local passed via `varargs` or callback to an unresolved external (`unresolved_varargs.cp`, `unresolved_callback.cp`) | Medium | STRICT FFI gate | DEFAULT accepts; `check --strict` fails closed with `[CPLUS-FFI]` | PARTIAL |
| F6 | Direct conditional `if (c) *out = &local;` | High | same | Already rejected (`[CPLUS-LIFETIME]`) in DEFAULT and STRICT | FIXED (pre-existing) |

### 2. Conditional ownership leaks

| ID | Reproducer | Severity | Location | Expected / Observed | Classification |
| --- | --- | --- | --- | --- | --- |
| F7 | Early return or loop exit keeping an allocation live (`leak_possible_early.cp`, `leak_possible_loop.cp`) | Medium | `compiler/Sema/StaticBoundsCheck.cpp` `checkCfgDataflow`/`analyzeFlowRange` | Detect leak on partial path; formerly accepted. Now emits `[CPLUS-SAFECC] possible memory leak` note in DEFAULT and STRICT (rc 0) | PARTIAL (advisory note, not rejection) |
| F8 | `if (c) p = malloc(...);` overwriting a live pointer | Medium | same | Already rejected (`memory leak: allocation held by 'p' is overwritten`) | FIXED (pre-existing) |
| F9 | `goto`/`switch` path skipping release (`leak_goto_skip.cp`, `leak_switch_skip.cp`) | Medium | same | `goto` keeps only the cleanup warning; `switch` leak accepted; path facts killed conservatively | UNSUPPORTED-BY-DESIGN |
| Safe control | `if (!p) return -1; ... free(p);` (`leak_null_guard_ok.cp`) | — | same | Accepted, no diagnostic; null-guard casts `p == (T *)0` now recognised | FIXED |

### 3. Path-sensitive CFG analysis

- Definite initialisation already uses Clang's CFG dataflow
  (`checkDefiniteInitialization`), e.g. `if (argc > 1) p = malloc(); free(p);`
  is rejected by Clang's `-Wsometimes-uninitialized` diagnostic.
- The token-level ownership flow in `StaticBoundsCheck.cpp` is path-sensitive
  for `if/else` (fork/join) and `while/for/do` (4-iteration fixed point).
  Before this round it only reported allocations live at *every* exit. The
  round-3 change records the return token position at each exit and reports a
  live allocation on any exit reached after its allocation site.
- Missing path sensitivity: `switch`/`goto`/ `break`/`continue` still kill
  the token facts conservatively (no false positives, but no leak detection on
  those edges). Bounded, sound choices; classified PARTIAL/UNSUPPORTED.

### 4. Cross-TU pointer effects

- Sibling-TU free effect reaches the caller: `xtu_free_main.cp` +
  `xtu_free_helper.cp` rejects the use-after-free in DEFAULT and STRICT.
- Sibling callback that frees an argument is detected (`x3` probe, callback
  double-free).
- Sibling function that stores a caller pointer (`xtu_store_main.cp` +
  `xtu_store_impl.c`): DEFAULT accepts, STRICT fails closed with
  `[CPLUS-FFI]` — PARTIAL (no cross-TU store summary).
- Unresolved external with pointer effects (`unresolved_ext.cp`): DEFAULT
  accepts, STRICT fails closed — PARTIAL. Cross-TU stale handle after address
  reuse remains UNSUPPORTED-BY-DESIGN (no generation bits in a raw pointer).

### 5. Borrow limitations

- Enforced: one call receiving the same object twice through written-through
  parameter slots (`both(&x, &x)` -> `[CPLUS-BORROW] exclusive mutable borrow
  violated`, `excl_addr.cp`).
- Not expressible today: read/write overlap `fill(b, b)` accepted
  (`excl_readwrite.cp`), across-statement aliasing accepted, 64-bit pointer
  representation unchanged. Feasibility analysis remains in
  `docs/spec/models/borrow-exclusivity.md` §3–§4: no C ABI change is needed,
  but borrow intervals and callee write summaries for TUs outside the
  translation unit would be required. Classification: UNSUPPORTED-BY-DESIGN.
- Verified distinct-field aliasing (`two(&s.a, &s.b)`) stays accepted.

## PR

See the pull request against `develop` listed in the thread report. Commits
are small and atomic; every commit is authored by Haseeb with no AI
`Co-authored-by` trailer.

## Needs

None blocking. Optional follow-up: make the conditional-leak note a hard error
under STRICT once existing compile-pass fixtures that rely on early returns
without releasing are reviewed.

## Cost

Zero-dollar agent run on the local macOS arm64 device; one Release `c+` build
and the standard gates (ABI gate 62.7 s, full suite 201.6 s).

## Lesson

The escape check was name-based and single-hop; resolving the address source
through the existing `localAddrVars_`/`stackFieldOwner_` facts was enough to
close copy chains, integer round-trips and field reads without new dataflow.
Path-sensitive leak reporting must account for `if (!p) return` guards and
`managed` RAII lowering before it can be a hard error; otherwise it rejects
valid corpus code.
