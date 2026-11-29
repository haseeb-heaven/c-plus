# STL extension memory model

**Status: documentation only.** This note describes the memory model that the
C+ STL extension builds on. It adds no syntax, no keywords, no library code and
no compiler change. Every claim below is sourced from files in this repository
at commit `a0b44b5e`; nothing is inferred from upstream Goose source that is not
checked in here.

The companion API table is [STL_EXTENSION_API.md](STL_EXTENSION_API.md).

## 1. Sources of truth

| File | Verifiable fact |
| --- | --- |
| `stdlib/datastack.hp` | Thread-local bump stack; `STDLIB_DATASTACK_RESERVE` = 256 MiB, `STDLIB_DATASTACK_COMMIT` = 1 MiB; 16-byte slot rounding; one-store scope rewind; top-of-stack `realloc` grows in place. |
| `libc/src/stdlib/datastack_tls.c` | Single TLS definition of `stdlib_tls_datastack` (layout-mirroring C struct, thread-exit destructor falls back to a pthread key). |
| `stdlib/scoped_mem.hp`, `stdlib/cplus_stack.hp` | Additive facades: `stdlib_scoped_scope` / `goose_scope` record `saved_top` + generation and `drop()` restores the top with one store; no Goose code copied. |
| `stdlib/arena.hp`, `stdlib/mempool.hp` | Chained-block arena with generation-invalidating O(1) reset; slot pool with stable refs and stale-handle refusal. |
| `stdlib/alloc_iface.hp` | `stdlib_allocator` vtable: `alloc` / `realloc` / `release` / `reset`; `stdlib_heap_allocator()` has no bulk reset; `stdlib_scratch_allocator()` comes from `datastack.hp`. |
| `stdlib/view_lifetime.hp` | Out-of-band registry; tokens never reused; views retired when the owner buffer is released, reallocated or rewound. |
| `stdlib/no_heap.hp`, `docs/stdlib/NO_HEAP_MODE.md` | Opt-in `CPLUS_NO_HEAP` compile-time refusal of raw and C+ heap calls in C+ source only. |
| `third_party/ctl/PROVENANCE.md`, `third_party/ctl/README.md` | Vendored rurban/ctl pinned at `ede5f455392f2380dd16aead26835eece6cd20e4` (MIT); CTL is plain C with raw `malloc`/`calloc`/`realloc`. |
| `examples/cplus_syntax/ctl_datastack_shim.cp` | One-time C ABI shim maps CTL `malloc`/`calloc`/`realloc` to `stdlib_datastack_alloc` and makes `free` a no-op. |
| `examples/cplus_syntax/C+_051..055_*.cp` | Gated C+ examples using RAII wrappers + `stdlib_scratch_scope`; 055 proves durable-below-mark / scratch-above-mark with `top_restored 1`. |
| `docs/DESIGN_PROVENANCE.md`, `docs/stdlib/SCOPED_MEMORY_DESIGN.md` | GooseLang is an architectural inspiration only; no copied compiler, runtime, GC or standard-library source. |

## 2. The data stack (heap-free scratch region)

A data stack is one large reserved address region per thread with a single
bump pointer (`base` / `top` in `stdlib/datastack.hp`). Backing storage is
either a VM reservation committed on demand or a checked-heap buffer fallback;
`backing` selects the mode. Defaults are a 256 MiB reserve and 1 MiB commit
granularity. Allocation rounds every request up to a 16-byte slot so returned
pointers stay aligned for SIMD and over-aligned structs, whatever alignment the
caller asked for.

There is **one allocation per thread for the backing region**, not one
allocation per container element. Container bytes are bumps inside that
region, so the hot path has no `malloc`, `free`, or GC pause.

## 3. Grow without moving

`stdlib_datastack_realloc()` (`stdlib/datastack.hp`) has two paths:

- **Top-of-stack block.** When the caller's pointer equals
  `top - old_slots`, growth extends the bump pointer in place, commits the
  newly covered pages first, and **returns the same pointer**. Shrinking
  moves `top` back. No copy, no new allocation, no iterator/view invalidation
  caused by the reallocation itself.
- **Non-top block.** Any other live block is copied into a fresh bump
  allocation; the old bytes remain valid until the enclosing scope rewinds.

`stdlib_datastack_release()` is a single subtract **only** for a top-of-stack
block; invalid or non-top frees are no-ops, and the scope checkpoint is what
reclaims the region. The generation counter guards marks against a
reset/destroy in another translation unit.

This is the mechanism behind stable growth for the typed C+ vector and for a
CTL string buffer allocated at the top of its private VM-backed stack. C+
containers that can grow keep live element addresses stable by allocating
segments, nodes, or blocks separately. In particular, the C+ flat set/map and
multiset/multimap spellings use CTL trees, SwissMap and HashMap use CTL unordered
trees, and BitVector stores each boolean in a CTL list node. These C+
compatibility spellings retain their source API but not the contiguous backing
storage of their ISO C++ namesakes. Fixed arrays and bounded in-place vectors do
not grow, and borrowed views do not allocate.

## 4. Scope reclamation

`stdlib_scratch_scope` (and its additive alias `stdlib_scoped_scope`) saves
`top` plus the stack generation at construction. `drop()` restores the
saved top in **one store**, guarded by the generation check, so nested scopes
compose and a stale mark is refused instead of corrupting the stack. Before
rewinding, `stdlib_datastack_retire_rewound()` retires view tokens only for
the half-open byte range being reclaimed, so views into still-live outer
scopes stay valid. Debug builds poison rewound bytes with `0xDD`; release
builds keep the exact one-store rewind.

Example 055 (`examples/cplus_syntax/C+_055_CTLScopedHybrid.cp`) records a
durable CTL vector below the inner mark, allocates a scratch bonus above it,
drops the inner scope, and prints `top_restored 1` while the durable values
survive. That is the scope-reclamation contract in executable form.

## 5. Policy tags

Policies are existing C+ allocator bindings, not new syntax. A container
selects one at construction; the C ABI is untouched.

| Tag | Binding | Reclaim | Source |
| --- | --- | --- | --- |
| `scratch` | `stdlib_scratch_allocator()` (thread data stack) | One-store scope rewind; no per-object free | `stdlib/datastack.hp` |
| `arena` | `stdlib_arena` / `stdlib_arena_from_buffer` | O(1) generation-invalidating reset | `stdlib/arena.hp` |
| `heap` | `stdlib_heap_allocator()` (checked allocator) | Explicit `drop()` / `release`; no bulk reset | `stdlib/alloc_iface.hp` |
| `no-heap` | `CPLUS_NO_HEAP` + `stdlib/no_heap.hp` | Compile-time refusal of direct heap calls in C+ source | `docs/stdlib/NO_HEAP_MODE.md` |
| `borrow` | `ctl_span`, `string_view`, `slice` | No allocation; owner must outlive the view; tokens checked at runtime | `stdlib/ctl_span.hp`, `stdlib/string.hp`, `stdlib/vector.hp` |

`vector_in(allocator)` and `string_in(allocator, text)` bind the existing C+
containers to any of the allocator-backed policies. CTL-backed examples do not
expose an allocator: their C ABI shim bakes in the `scratch` policy.

## 6. Why there is no malloc/free/GC

- Container code in `stdlib/` uses `stdlib_allocate`/`stdlib_reallocate`/
  `stdlib_deallocate`, so failures are reported through `error*` and metadata
  lives in side tables; raw `T *` stays one word (`docs/stdlib/CTL_ADOPTION_MATRIX.md` §2,
  `README.md` "Same C ABI").
- The five gated CTL examples never call an allocator in their own source: the
  shim redirects CTL's C allocations to the data stack and makes `free` a
  no-op; one scope rewind reclaims everything (`examples/cplus_syntax/README.md`).
- `CPLUS_NO_HEAP` is an **opt-in source policy**, not removal of the C
  allocator. `malloc`/`free` remain for precompiled C libraries, legacy C
  mode and the C ABI; gate: `NO_HEAP_TEST 2 2 0` (`tests/stdlib/no_heap/run.sh`).
- Reclamation is deterministic `drop()` + scope rewind, not tracing. There is
  no garbage collector anywhere in the C+ runtime.

## 7. Explicit non-goals

1. **No Goose syntax.** `goose_scope`/`goose_stack` in `stdlib/cplus_stack.hp`
   are additive C+ aliases over C+ infrastructure; C+ source keeps its own
   class/drop syntax. No Goose compiler, file or keyword is imported.
2. **No standard-header modification.** Nothing in `third_party/ctl/` is
   edited to add safety; adapters are thin wrappers. `sizeof`/`alignof` of
   C structs, unions and raw pointers never change; metadata stays out of band.
3. **No new features or keywords** in the compiler; this document only warns
   about already-existing C+ constructs.
4. **No blanket safety claim.** CTL is plain C with unchecked assertions and
   silent OOM paths (`docs/stdlib/CTL_ADOPTION_MATRIX.md` §4); a C+ adapter is
   required before any CTL container is treated as checked.
5. **No equivalence claim** with Goose's compile-time lifetime model. C+ uses
   runtime tokens because C+ classes lower to plain C structs with no borrow
   parameters (`stdlib/view_lifetime.hp`).
6. **No fabricated benchmarks.** The only measured statements repeated here
   are the checked-in bucket verdicts: `BENCH_SCOPED 5 5 0`
   (`benchmarks/scoped_bump/run.sh`) and `NO_HEAP_TEST 2 2 0`.

## 8. Re-verify

```sh
sh benchmarks/scoped_bump/run.sh          # BENCH_SCOPED <cases> <pass> <fail>
sh tests/stdlib/no_heap/run.sh            # NO_HEAP_TEST <cases> <pass> <fail>
sh tests/cplus_syntax/run_ctl.sh          # CPLUS_SYNTAX_CTL <cases> <pass> <fail>
CPLUS_CC=/usr/bin/clang sh tests/ctl/run_ctl_tests.sh
```

A passing gate is evidence for the recorded host, inputs and toolchain, not a
memory-safety proof.
