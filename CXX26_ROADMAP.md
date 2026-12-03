# C++26-inspired roadmap — status audit for issue #276

Issue [#276](https://github.com/haseeb-heaven/c-plus/issues/276) asks C+ to
adopt **selected** C++26 language and library ideas that fit the existing
ownership model, C-compatible source model and native C ABI. It is deliberately
not a request to clone C++26.

This page is the honest status of every proposed item against the current
tree. "Done" means the capability exists, is documented and has a checked test.
"Partial" means a working subset exists and the gap is named. "Deferred" means
no code is planned until the stated precondition is met.

> Repository guardrail: this tree is in stabilization/bug-fix mode. This
> audit does **not** add keywords or upstream-ABI changes; anything marked
> deferred stays deferred until the design constraints below are satisfied.

## Phase 0 — correctness foundations

| Item | Status | Evidence | Remaining gap |
| --- | --- | --- | --- |
| Checked integer arithmetic | **Done (selected scope)** | `stdlib/advanced_types.hp` now exposes checked add/sub/mul for `int32`, `uint32`, `int64` and `uint64`; `stdlib/alloc_policy.hp` owns the shared overflow rule (`stdlib_count_size_overflow`) and the alignment helpers; `stdlib/error.hp` routes `stdlib_calloc` through `stdlib_count_size_overflow` instead of an inline builtin. Boundary coverage: `tests/stdlib/upstream_reuse/alloc_policy.cp` (92 checks, `ALLOC_POLICY_FAILURES 0`), wired into `tests/stdlib/upstream_reuse/run_memory_safety.sh` (`MEMSAFE 6 6 0`). | Container growth paths that already carry their own `error`/limit checks are not rewritten; each new growth site must use one of these helpers. |
| Contract checks | **Partial** | Checked operations return `error`/status; `stdlib/ctl_span.hp`, `stdlib/gsl_adapt.hp`, `stdlib/alloc_policy.hp` document and enforce preconditions and return `STDLIB_CATEGORY_BOUNDS` instead of asserting | No dedicated `precondition`/`postcondition` macro. Adding one is a language-surface decision, so it is deferred rather than improvised. |
| Initialization-state diagnostics | **Partial** | Compiler ownership/safety passes (`compiler/Analysis/OwnershipAnalysis.cpp`, `compiler/Sema/AstSafetyCheck.cpp`); containers fail closed to an empty state after a failed constructor (#274) | No debug-runtime shadow memory. That needs a design for cost and ABI neutrality before code. |
| Audit STL failure paths | **Done** for associative/nested containers | #272, #273, #274, #275 fixes and regressions (`tests/cplus_stl/examples/template_nested_owning.cp`, `template_issue272_output_tag.cp`, `template_issues_273_275.cp`); `tests/cplus_stl/run_memory_audit.sh` → `CPLUS_MEMORY_AUDIT 8 8 0`; `tests/fuzz10k_e2e/run.sh` → `FUZZ10K_E2E 10000 10000 0 0 0 0` | Continue the same audit for any new container; no open defect is claimed here. |
| Checked access APIs | **Partial** | `stdlib/cplus_stl_span.hp` (`at` with `error*`), `stdlib/ctl_span.hp` (`ctl_span_at`, `ctl_span_slice`), `stdlib/gsl_adapt.hp` (`at`, `first`, `last`, `subspan`), `stdlib/cplus_stl/inplace_vector.hp` (`at`/`front`/`back` refuse out of range) | `vector`/`map` still expose unchecked paths where the public C+ API is already relied on. Keep unchecked only with explicit preconditions. |

## Phase 1 — container and view APIs

| Item | Status | Evidence | Remaining gap |
| --- | --- | --- | --- |
| Inplace-vector-style container | **Done (bounded scope)** | `stdlib/cplus_stl/inplace_vector.hp` — inline storage, no heap, `is_full()`, capacity 16; exercised by `tests/cplus_stl/examples/template_sequences.cp` and `tests/cplus_stl/run_seq.sh` | The binding is `int`/capacity-16 over CTL `inplace_vec16_int`. A general element-type version would be new codegen surface and is deferred. |
| Span-style non-owning view | **Done** | `stdlib/ctl_span.hp` (borrow-only `{data,len,elem_size}` plus liveness token), `stdlib/cplus_stl_span.hp` (`span` class) and `stdlib/gsl_adapt.hp` | Lifetime is enforced only for tracked heap storage; `*_init_unsafe` is the explicit caller-managed escape hatch. |
| Hive-style stable-address container | **Not selected (deferred)** | — | Iterator-invalidation and reclamation rules must be specified before implementation; the issue itself requires that before code. |

## Phase 2 — research items

| Item | Status | Reason |
| --- | --- | --- |
| Concurrent reclamation (hazard pointers / RCU) | **Not selected (deferred)** | No concurrency layer exists; memory-ordering and reclamation contracts must be written and tested first. |
| Compile-time metadata / reflection | **Not selected (deferred)** | Template lowering was being stabilized by #272–#275; that is green now, but a reflection subsystem is still a large new surface and is out of scope for stabilization mode. |
| Alignment utilities | **Done (selected scope)** | `stdlib/alloc_policy.hp` now provides `stdlib_align_is_power_of_two`, `stdlib_is_aligned`, `stdlib_align_up` and `stdlib_align_down`; `stdlib_size_class_round_up` delegates to `stdlib_align_up`, so one definition governs power-of-two and overflow rules. Covered by `tests/stdlib/upstream_reuse/alloc_policy.cp` and `run_memory_safety.sh`. | There is no language-level `align_of` vocabulary type; that would be new language surface and is deferred. |
| Modern utility types | **Partial** | `stdlib/optional.hp`, `stdlib/advanced_variant.hp`, `stdlib/advanced_atomic.hp`, `stdlib/error.hp` already cover optional/result-style error handling | Non-owning callable references and a unified `result<T, E>` are not present; adding either is new surface and is deferred. |

## Validation contract for future work

Every item above that moves from Partial/Deferred to Done must ship with:

1. positive and negative compile-time tests;
2. runtime boundary and invalid-input tests;
3. allocation-failure injection at each allocation point;
4. nested-container and repeated construct/mutate/clear/drop cycles;
5. UBSan (and ASan where the toolchain supports it) runs;
6. ABI and C-interoperability checks;
7. a measured memory/performance note against the current implementation.

Current green gates used by this audit:

```text
CPLUS_STL_ALL      242 242 0
CPLUS_MEMORY_AUDIT   8   8 0
FUZZ10K_E2E      10000 10000 0 0 0 0
PROOF_SUMMARY    pass=10 fail=0
MEMSAFE              6   6 0
```

## Design constraints (restated)

- Preserve the native C ABI and existing C source compatibility.
- Do not silently change container ownership or lifetime semantics.
- No hidden heap allocation in fixed-capacity or non-owning APIs.
- Make ownership, borrowing, invalidation and destruction rules explicit.
- Use explicit status/error results for recoverable failures.
- Keep debug instrumentation optional where it has material runtime cost.
- Separate compile-time guarantees from runtime checks and document both.
