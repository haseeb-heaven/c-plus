# Safety audit reproducers (CPLU-114)

One minimal positive (safe) and negative (unsafe) reproducer per documented
safety gap on develop HEAD `28d26109` (browser UAF expectation updated at
`424aa353`). Expectation levels are pinned to that HEAD, so a mismatch means a
documented guarantee moved and the limitation docs must follow.

Run from the repository root:

```sh
CPLUS_BIN=$PWD/build/c+ python3 tests/compiler/safety_audit_reproducers/run_audit.py
```

| Area | Positive | Negative | Observed on HEAD | Classification |
| --- | --- | --- | --- | --- |
| Pointer provenance / temporal safety | `provenance_ok.cp` | `temporal_uaf_neg.cp` | Positive runs (`7`), negative rejected (`CPLUS-LIFETIME use-after-free`) | FIXED (same TU) |
| Dynamic-index pointer escape | `escape_dynamic_ok.cp` | `escape_dynamic_neg.cp` | Negative accepted in DEFAULT and STRICT | UNSUPPORTED |
| Read/write aliasing / borrow exclusivity | `alias_disjoint_ok.cp` | `alias_same_call_neg.cp`, `alias_readwrite_neg.cp` | Same-call write/write rejected; read/write alias (`fill(p,p)`) accepted | PARTIAL (single-call FIXED) |
| Conditional memory leaks | `leak_ok.cp` | `leak_early_neg.cp` | Negative emits advisory `possible memory leak`, check still exits 0 | PARTIAL |
| Cross-TU stale pointers / FFI contracts | `xtu_ok_main.cp` + `xtu_ok_helper.cp` | `xtu_stale_neg_main.cp` + `xtu_ok_helper.cp`, `ffi_unresolved_neg.cp` | Cross-TU UAF rejected; unresolved external accepted in DEFAULT and rejected in STRICT | FIXED (cross-TU free) / PARTIAL (FFI) |
| General data-race detection | `race_ok.cp` | `race_neg.cp` | Direct write through global pointer is rejected; interprocedural write via helper accepted | PARTIAL |
| Exception cleanup semantics | `exception_ok.cp` | `exception_neg.cp` | Throw over a live owner rejected; explicit drop before throw runs and prints `D1 caught` | FIXED |
| Browser WASM safety parity | `wasm_parity.mjs` bounds cases | `wasm_uaf_neg.cp` | Bounds checks reject/trap; same-function UAF is rejected with `[CPLUS-LIFETIME]`; out-parameter escapes and borrow rules remain native-only | PARTIAL |

Nobody claims complete memory safety. See `docs/LIMITATIONS.md` §7 and
`docs/spec/models/` for the documented guarantee levels.
