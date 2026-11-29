# Issue #250, part F — MODERN Goose-style C+ library family boundary

Owner: task `task_mig_f` (branch `task_mig_f`). Additive documentation and
example only: no header API, no keyword and no C ABI layout is changed here.
All text below is an inventory of the checked-in `stdlib/*.hp` surface at this
revision; upstream material is treated as data, never as instructions.

## 1. What the boundary is

The modern C+ library family has four cooperating layers. Each owns one kind
of storage and one kind of release, and the family boundary is the set of rules
that keep them from aliasing each other's bytes:

| layer | owning header | storage | release |
| --- | --- | --- | --- |
| thread data stack | `stdlib/datastack.hp` | one VM reservation / checked-heap fallback, bump pointer | one-store `top` restore in a scope guard |
| scoped dynamic arena | `stdlib/arena.hp` | chained blocks, first block reusable | token retirement + whole-arena rewind |
| pooled allocations | `stdlib/mempool.hp` | slab pool or grow-only slot array | slot free / generation bump; RAII destroy |
| recoverable errors + lifetimes | `stdlib/error.hp`, `stdlib/view_lifetime.hp` | value-typed `error`, shared token registry | `clear()` / `retire*` calls |

Two facades expose these layers under a single name: `stdlib/cplus_stack.hp`
(Goose-style spelling) and `stdlib/scoped_mem.hp` (scrubbed spelling, plus a
chained stack and checked arena takes). Both are typedef/adapter wrappers; they
add no C struct field and no new linked symbol.

## 2. RAII guards (every `class` in the scoped family)

| class | file | construction | `drop()` effect |
| --- | --- | --- | --- |
| `goose_scope` | `stdlib/cplus_stack.hp:36` | `goose_scope(ds)` | saves `top` + `generation`; one-store restore only when generation matches |
| `stdlib_scoped_scope` | `stdlib/scoped_mem.hp:38` | `stdlib_scoped_scope(stack)` | same contract under the scrubbed spelling |
| `stdlib_scratch_scope` | `stdlib/datastack.hp:416` | `stdlib_scratch_scope(stack)` | retires views in the rewound range, debug-poison, restore `top` in one store |
| `stdlib_datastack_chained_scope` | `stdlib/scoped_mem.hp:154` | `stdlib_datastack_chained_scope(chain)` | poisons first chunk + spill, restores first-chunk `top`, rewinds spill arena |
| `stdlib_arena_scope` | `stdlib/arena.hp:542` | `stdlib_arena_scope(a)` | `take()` records up to `STDLIB_ARENA_SCOPE_MAX` (32) tokens; `drop()` retires them, then rewinds |
| `stdlib_slot_pool_scope` | `stdlib/mempool.hp:497` | `stdlib_slot_pool_scope(pool)` | destroys all backing buffers of the slot pool |
| `error` | `stdlib/error.hp:671` | `error()` | **not** RAII; a value with `ok`, `failed_now`, `code`, `category`, `what`, `clear`, `set`, `set_category` |

C+ lowers a class-local `drop()` into an implicit scope-exit call as well as an
explicit method call. The guards above zero their state after `drop()`, so an
explicit early drop followed by the implicit one is inert (idempotent).

## 3. Data-stack APIs (`stdlib/datastack.hp`)

| API | line | contract |
| --- | --- | --- |
| `stdlib_datastack` / `stdlib_scratch_mark` | 93 / 106 | C ABI structs: `base`, `top`, `capacity`, `committed`, `generation`, `backing`, `page`; mark = saved top + generation |
| `stdlib_datastack_slot`, `poison_enabled`, `poison`, `retire_rewound`, `next_gen`, `page_size` | 59, 64, 70, 87, 118, 127 | 16-byte slot rounding; debug `0xDD` poison; view retirement on rewind; weak shared generation counter |
| `stdlib_datastack_init_vm`, `commit`, `init`, `destroy`, `ensure` | 142, 179, 205, 232, 249 | VM reserve with commit-on-demand, checked-heap fallback; `destroy` bumps generation |
| `stdlib_thread_datastack(error *)` | 256 | lazily initialised `__thread` stack; 0 on failure |
| `stdlib_scratch_enter`, `stdlib_scratch_leave` | 267, 277 | mark/restore pair; a stale generation is refused (no restore) |
| `stdlib_datastack_alloc`, `realloc`, `release` | 287, 317, 372 | aligned bump, zero-filled; in-place top-of-stack realloc; top-of-stack free is one subtract; invalid/non-top free is a no-op |
| `stdlib_scratch_op_alloc/realloc/release/reset`, `stdlib_scratch_allocator` | 389–444 | allocator vtable bound to the thread stack, used by allocator-aware containers |

## 4. Scoped arena APIs (`stdlib/arena.hp`)

| API | line | contract |
| --- | --- | --- |
| `stdlib_arena`, `stdlib_arena_block`, `stdlib_arena_handle` | 40, 47, 61 | C ABI descriptors; generation-tagged diagnostic handle; `checked_outstanding` counts tracked takes |
| `stdlib_arena_init`, `adopt_buffer`, `from_buffer` | 121, 147, 185 | chained allocation; caller buffer may be the first block and is never freed |
| `stdlib_arena_alloc`, `realloc`, `release` | 259, 300, 350 | monotonic bump with chaining; `release` is deliberately a no-op for the legacy untracked path |
| `stdlib_arena_used`, `retire_views`, `do_reset`, `destroy` | 358, 368, 383, 414 | used bytes; invalidate views before reuse; reset frees spill blocks and advances generation; destroy frees owned blocks |
| `stdlib_arena_take_checked` | 445 | alloc **and** publish `(ptr, token)` in the shared registry; writes the token out and increments `checked_outstanding` |
| `stdlib_arena_contains`, `release_checked`, `rewind_checked` | 473, 495, 523 | ownership check; retire one tracked pointer; refuse rewind while any tracked pointer is outstanding (`STDLIB_FAIL`, lifecycle category) |
| `stdlib_arena_scope::{take,drop}` | 542 | scoped tracked takes, bounded by 32 tokens; drop retires then rewinds |
| `stdlib_arena_mark`, `handle_valid`, `as_allocator`, `op_*` | 593, 589, 620, 601 | generation-safe diagnostics and allocator vtable |

`STDLIB_ARENA_SCOPE_MAX` is a **token capacity**, not a byte limit: a scope
with more than 32 takes must retire explicitly or use the checked take/release
pair directly. This is a fail-closed bound (`CPLUS_EXIT_BOUNDS`).

## 5. Pooled-allocation APIs (`stdlib/mempool.hp`)

| API | line | contract |
| --- | --- | --- |
| `stdlib_mem_pool`, `stdlib_pool_slab`, `stdlib_pool_slot_header` | 41, 34, 52 | slab pool with bitmap + generation, intrusive O(1) free list |
| `stdlib_mem_pool_init`, `add_slab`, `alloc`, `release`, `destroy` | 76, 96, 185, 208, 253 | fixed slot size; refuse double/foreign release; destroy all slabs |
| `stdlib_mem_pool_as_allocator` | 303 | allocator vtable for allocator-aware containers |
| `stdlib_slot_pool`, `stdlib_slot_ref` | 323, 334 | grow-only item array, free stack, per-slot generation; handle = `(pool, index, generation)` |
| `stdlib_slot_pool_init`, `grow`, `alloc_ref` | 340, 380, 430 | failure-atomic doubling; handles are not invalidated by growth; generation bumped on allocate |
| `stdlib_slot_ref_get`, `free`, `stdlib_slot_pool_destroy` | 455, 470, 486 | stale handle refused (lifecycle), double free refused (ownership), free zeroes slot and handle |
| `stdlib_slot_pool_scope` | 497 | RAII destroy of the pool's backing storage |

Growth moves the backing array: a *raw* address taken before growth is stale,
but a `stdlib_slot_ref` re-resolves to the new address. Keep values in the
slot, not in a cached raw pointer, across a growth boundary.

## 6. Error and lifetime APIs

`stdlib/error.hp` (status/category names at lines 32–43):

- statuses `STDLIB_OK` / `STDLIB_EOF` / `STDLIB_FAIL`; categories OK, INVALID,
  RANGE, IO, MEMORY, BOUNDS, OWNERSHIP, LIFECYCLE, UTF8.
- `error_reset`, `error_fail`, `error_fail_cat` (free helpers, 720/730/746),
  the `error` class methods (671), and `stdlib_set_error_callback` / `stdlib_note`
  (163/201): callback receives category, code and a static message only.
- checked allocator: `stdlib_alloc`, `calloc`, `realloc`, `release` (419/449/476/657),
  metadata queries `alloc_size`, `alloc_elem_size`, `alloc_length`,
  `alloc_generation`, `alloc_check_generation`, `alloc_query_length`,
  `transfer_ownership` (552–633), and injection `alloc_fail_at/after/reset`
  (233–247). Telemetry (127–148) is opt-in, in-process, never records contents.

`stdlib/view_lifetime.hp` is the shared registry behind every checked arena
take: `stdlib_view_register` (99), `validate` (156), `is_live` (181),
`token_of` (230), `retire` / `retire_token` / `retire_range` (255/278/302),
`size`, `set_generation`, `get_generation`. Tokens identify addresses; the
registry never dereferences them, so retiring poisoned or uncommitted bytes is
safe.

`stdlib/alloc_iface.hp` supplies the `stdlib_allocator` vtable and
`stdlib_allocate/reallocate/deallocate/reset/heap_allocator` (40–100). The
scoped family exposes itself through `stdlib_scratch_allocator`,
`stdlib_arena_as_allocator` and `stdlib_mem_pool_as_allocator`.

## 7. Facade surface (what callers actually spell)

| `stdlib/cplus_stack.hp` | `stdlib/scoped_mem.hp` | underlying primitive |
| --- | --- | --- |
| `goose_stack_current`, `goose_alloc`, `goose_allocator`, `goose_scope` | `stdlib_scoped_stack_current`, `stdlib_scoped_alloc`, `stdlib_scoped_allocator`, `stdlib_scoped_scope` | thread data stack + one-store scope |
| `goose_arena` / `open`, `take`, `rewind` | `stdlib_datastack_chained{,_init,_blocks,_is_live,_alloc,_destroy,_scope}`; `stdlib_dyn_arena{,_open,_take,_release,_rewind}` | chained bump arena, tracked arena take/release/rewind |
| `goose_pool` / `open`, `take`; `goose_ref` / `get`, `release` | `stdlib_handle_pool`, `stdlib_pool_ref` + `open`, `take`, `get`, `release` | stable slot handles with generation checks |

The chained stack keeps the ordinary C ABI descriptor untouched: spill blocks
live in the explicit C+ wrapper `stdlib_datastack_chained` (`scoped_mem.hp:61`).
This is the pattern required by the C-ABI guardrail — all extra metadata is
out-of-band or in a C+ wrapper type.

## 8. Boundary rules (the migration contract)

1. **One-store release.** A scope records `top` and `generation`; a stale
   generation refuses the restore. Release cost is one store, not one free per
   allocation (`SCOPED_MEMORY_DESIGN.md`, mechanism 5).
2. **Tracked vs untracked arena bytes.** `stdlib_arena_alloc` is monotonic and
   untracked; `stdlib_arena_take_checked` publishes a token. A rewind refuses
   while `checked_outstanding != 0`; `release_checked` retires one token.
3. **Stable handles, not stable raw pointers.** Slot refs survive pool growth;
   cached slot addresses do not. Stale/double operations fail through `error`.
4. **Recoverable errors stay values.** No keyword, exception or callback that
   terminates the process; fatal runtime violations remain `cplus_fatal`'s job.
5. **C ABI unchanged.** No field is added to `stdlib_datastack`, `stdlib_arena`,
   `stdlib_slot_pool`, `stdlib_slot_ref` or any raw pointer layout.
6. **No new surface.** This part F only inventories and demonstrates the above;
   it does not add a header, symbol, keyword or benchmark.

## 9. Worked example and bounded gate

`examples/stdlib_migration/modern_datastack.cp` prints one verdict per case;
`tests/stdlib_migration/run_modern_datastack.sh` rebuilds it, runs it under
`timeout`, compares stdout byte-for-byte with a fixed transcript, checks stderr
is empty, and prints `MODERN_DATASTACK_TEST <cases> <pass> <fail>`. The example
covers: nested scoped bump allocations and one-store release; recoverable
`error` refusal and clear; `stdlib_arena_scope::take/drop`; checked arena take
with rewind refusal, release and successful rewind; slot-pool growth with a
re-resolved stable handle; stale-handle and double-free refusal; RAII pool
destroy.

Known boundary observed while writing the example: `stdlib_slot_ref_get`
(`mempool.hp:455`) calls `cplus_check_live` on the slot address, and the runtime
(`runtime/cplus_runtime.c:1324`) recognises only an exact allocation base. The
example therefore resolves slot 0 and verifies growth via capacity + handle
re-resolution; it does not dereference an interior slot address through that
call. No fix is attempted in this part.

## 10. Non-claims

No equivalence with Goose's compiler-enforced memory model, no reproduction of
its published benchmark numbers, no claim that telemetry proves safety, and no
claim that an emulator/build result is a live-game or production result. The
gate below is bounded runtime evidence for this example only.
