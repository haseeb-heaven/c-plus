# Core memory philosophy — speed and security from scoped-memory-style allocation

This is the normative design rule for C+ standard and safer libraries. It
explains **how** the libraries are meant to be fast and safe, and what is
explicitly out of scope. Architecture inspiration: `aardappel/goose`
(Apache-2.0), read directly; **no Goose source was copied**.

## The six rules

1. **Arena-first, heap-last.** C+ safe code allocates from a VM-reserved data
   stack (`stdlib/datastack.hp`), a dynamic arena (`stdlib/arena.hp`) or a slot
   pool (`stdlib/mempool.hp`). The checked heap is the backing allocator for
   those structures and the compatibility boundary for ordinary C — never the
   default per-object allocator of C+ hot paths.
2. **One-store release.** A scope records the stack top and generation;
   `drop()` restores the top with one store. No per-object frees, no destructor
   cascades, no allocator calls on the frame exit path.
3. **Never move live data.** Growth commits more VM pages or adds arena blocks;
   previously handed-out addresses stay valid. Where values must be referenced
   across growth, callers hold a `stdlib_slot_ref` (index + generation), never
   a raw pointer into a reallocated array.
4. **Refuse, don't trust.** Stale handles return errors (codes 103/104) instead
   of dereferencing recycled storage. Bounds/null/overflow checks are explicit
   and recoverable through `error*`; safety additions are additive and do not
   change the ordinary C ABI.
5. **Opt-in strictness.** `-DCPLUS_NO_HEAP` + `stdlib/no_heap.hp` makes raw heap
   calls a compile-time refusal; ordinary C and precompiled C libraries keep
   `malloc/free`. Strict mode is a policy for C+ source, not a claim about C.
6. **Measure, don't assert.** Speed claims come from bounded benchmark verdicts
   (`BENCH_SCOPED 4 4 0`, `SCOPED_APPS_BENCH 3 3 0`); safety claims come from
   reproducible runner lines (`EDGE1000`, `PR31_LIBC`, `PR33_VERIFY`, `MEMSAFE`).
   Exact timings and "equivalent to Goose/Rust" claims are not made.

## Facade

`stdlib/scoped_mem.hp` is the single entry point: `stdlib_scoped_stack_current`,
`stdlib_scoped_alloc`, `stdlib_scoped_scope`, `stdlib_dyn_arena_open/take/rewind`, `stdlib_handle_pool_open/
take`, `stdlib_pool_ref_get/release`. All new modern libraries (`sqldb.hp`,
`gameeng.hp`, `web.hp`, `nuklear_cpp.hp`, `ctl_span.hp`) follow the same model:
fixed slots or scoped scratch storage, no per-object malloc on the hot path.

## Non-claims

- No Goose compiler analysis (static stack counting, checkfree, small relative
  links) is replicated.
- No 100% memory-safety proof; no Rust/Fil-C equivalence.
- The checked heap remains legitimate for backing allocations and C ABI
  compatibility; "no heap" applies only to opt-in C+ source policy.

## Evidence index

`docs/stdlib/SCOPED_MEMORY_DESIGN.md`,
`docs/stdlib/SCOPED_MEMORY_PROVENANCE.md`,
`docs/stdlib/SCOPE_ESCAPE_LIMITS.md`, `docs/stdlib/MODERN_SAFER_EVIDENCE.md`,
`docs/stdlib/NO_HEAP_MODE.md`, `docs/stdlib/GAME_GUI_UPSTREAM_ADOPTION.md`,
`docs/AGENT2_FINAL_STATUS_2026_11_25.md`.

## Issue #252 roadmap status

**In place and evidenced (library/runtime harnesses):**

- `tests/stdlib/goose_memory.cp` → `SCOPED_MEMORY 0`: VM reserve/commit,
  in-place top realloc, slot indices/generations, stale-refusal 103 and
  double-free refusal 104.
- `tests/stdlib/scoped_mem/run.sh` → `SCOPED_MEM 0`: scoped facade one-store
  scope release, dynamic arena rewind, stable pool refs.
- `tests/stdlib/goose_mem/run.sh` → `GOOSE_MEM 0`: legacy Goose-named facade
  proof (same behaviours, old API names).
- `tests/compiler/issue252_datastack/run.sh` → `ISSUE252 0`: scope
  reclamation and handle stability across growth; registered as CTest
  `issue252_datastack` in `CMakeLists.txt`.
- `benchmarks/scoped_bump/run.sh` → `BENCH_SCOPED`: bucketed
  bump-vs-checked-heap verdict only, not an absolute timing or Goose-parity
  claim.
- `apps/legacy_examples/scoped_memory/` and `apps/legacy_examples/ctl_demo/`:
  scoped scratch plus persistent CTL container workloads.

**Explicitly not implemented (compiler/Agent 1 side — the harnesses above
exercise runtime/library behaviour, not compiler-managed memory):**

- Static data-stack counting and value-to-stack assignment in the AST/CFG.
- `checkfree`-style compile-time bounds elimination with a single validated
  index type.
- Build-in-final-destination lowering for returned growable values.
- 1/2/4-byte relative links for arena/pool references.
- Compiler-enforced escape/borrow rejection for raw bump pointers and
  user-defined views; callers still rely on generation-checked refs and the
  contracts in `docs/stdlib/SCOPE_ESCAPE_LIMITS.md`.

The compiler items remain a handoff (see `docs/stdlib/SCOPED_MEMORY_DESIGN.md`);
none of them is claimed done by this status section.
