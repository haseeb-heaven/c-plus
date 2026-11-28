# Compatibility and memory model — C, C++, and the new C+ STL layer

**Status: documentation and audit evidence only.** This note adds no syntax, no
keyword, no compiler change, no header edit and no ABI change. It records the
compatibility policy as data and the exact audit output that supports (or
qualifies) it. Base: branch `compat_policy` from `cfba2e269` (`feature/nonnull-types`).
Author: Haseeb Heaven <haseeb_heaven@yahoo.com>.

Companion notes: [STL_EXTENSION_DESIGN.md](STL_EXTENSION_DESIGN.md),
[STL_EXTENSION_MEMORY.md](STL_EXTENSION_MEMORY.md),
[STL_EXTENSION_API.md](STL_EXTENSION_API.md),
[docs/abi/ABI_GATE.md](../abi/ABI_GATE.md),
[docs/stdlib/NO_HEAP_MODE.md](../stdlib/NO_HEAP_MODE.md).

## 1. The policy table

| Area | Legacy C / existing C++ | New C+ modern STL layer |
| --- | --- | --- |
| **C source** | Unchanged. Existing `.c` files compile as before. | Unchanged. New containers never edit or shadow a C header. |
| **C ABI** | Sacred. `sizeof`/`alignof` of C structs, unions and raw `T *` are unchanged. | Same sacred ABI. Metadata (generation, policy id, capacity) lives out-of-band in C+ wrappers/side tables; C ABI shims only translate allocation calls. |
| **C++ source** | Existing C++ code compiles as before: standard headers, classes and method spellings are untouched. | Source stays C++-looking: `vector<int>`-style type nouns and `push`/`push_forward`-style method names, implemented with existing C+ classes, inline helpers and macro aliases (no real `std::`, namespace or template frontend). |
| **C++ ABI** | Unchanged for legacy C++ code. | **May differ.** These are new C+ library types, not `std::` links: storage is compiler-managed Goose-style datastacks/arenas with scope reclamation instead of per-object heap, so object layout, ownership and release semantics are not promised compatible with an ISO C++ container ABI. |

## 2. Why C++-like source can have a different ABI

The new layer is a header-only C+ surface, not a C++ standard library. The
feasibility probes recorded in `docs/cplus/STL_EXTENSION_DESIGN.md` §1.1 show
that literal `std::vector<int, arena>`, `namespace` and angle-bracket
templates are rejected by the current driver. What works is a C++-shaped
*surface*: type nouns plus constructor-like construction and STL-style method
names lowered to plain C structs, static inline functions and preprocessor
aliases. Existing C++ source is unaffected because no C++ standard header is
modified, vendored or shadowed (the `run_cpp_compat.sh` header-hash check
compares 447 system headers).

ABI is a different question from spelling. The new containers bind to the
thread data stack (`stdlib/datastack.hp`), a bump-pointer region with one-store
scope rewind and top-of-stack growth in place, or to an arena with generation
invalidation. That is the Goose-style compiler-managed datastack model (as an
architectural inspiration only; no Goose compiler/runtime source is copied, see
`docs/DESIGN_PROVENANCE.md`). Because the storage and reclamation mechanism is
not `operator new`/`delete`, a `vector<int>`-looking C+ container is **not**
ABI-compatible with `std::vector<int>`, even though the call site reads like
C++. This is a deliberate property of a NEW library layer, not a change to any
legacy C++ ABI.

## 3. Explicit NO-HEAP rule for the new C+ modern libraries

Forbidden in user-facing C+ modern headers (`stdlib/stl/*.hp`,
`stdlib/cplus_stl/*.hp`): `malloc`, `calloc`, `realloc`, `free`,
`new`, `delete`, the C+ `cplus_new`/`cplus_dealloc` spellings, checked-heap
allocator calls, and any hidden heap fallback. Allocation must come from a
data stack, an arena seeded from caller storage, or fixed inline/stack storage;
reclamation is deterministic `drop()` or one-store scope rewind. There is no
garbage collector.

Allowed **outside** that scope: precompiled C libraries, legacy C mode, the
C ABI itself, C ABI shims that redirect a legacy C allocator to the data stack,
and vendored legacy C such as `stdlib/microui/`. "No heap" is an opt-in policy
for the new C+ layer, **not** a claim about the whole process. See §6.4 for
the verified invariant now enforced in the two shared primitives.

## 4. Audit method and scope

Requested pattern (raw grep): `malloc|calloc|realloc|free|new |delete ` over
`stdlib/stl/`, `stdlib/cplus_stl/`, `stdlib/datastack.hp`,
`stdlib/scoped_mem.hp`, `stdlib/arena.hp`, `stdlib/microui/`.

The committed gate `tests/cplus_stl/run_no_heap_audit.sh` narrows this to the
USER-FACING headers only: `stdlib/stl/*.hp` and `stdlib/cplus_stl/*.hp`,
excluding `*shim*` basenames, `third_party/`, `tests/out`, `.cp` sources and
all non-header files. It strips block comments, line comments and quoted
literals, then matches standalone allocator call spellings with a word
boundary. Prose such as "heap-free DataStack storage", identifiers such as
`stl_assoc_free_for` / `stdlib_datastack_realloc` / `cplus_stl_seq_realloc`
and locals such as `free_slot` are therefore not counted. Self-tests in the
script prove it still detects a real `realloc`/`free` call and ignores a
comment, a string and those identifiers.

Classification labels used below:
- **(i-a)** allowed — non-call hit (prose comment / quoted string / identifier) in a C+ modern header;
- **(i-b)** allowed — legacy C / C ABI shim call (shared C+ infrastructure
  has no allocator calls since the VM-only fix; see §6.4);
- **(ii)** forbidden — standalone allocator call in a user-facing C+ modern header.

## 5. Exact audit output

Positive run, from the worktree root (`sh tests/cplus_stl/run_no_heap_audit.sh`):

```text
CPLUS_STL_NOHEAP_AUDIT 23 0 PASS
```

stderr: `CPLUS_STL_NOHEAP_AUDIT note SELFTEST OK: real call seen; comments, strings and identifiers ignored`; exit status 0.

Negative control — one real `malloc(8)` call appended to a temporary copy of
`stdlib/stl/assoc_store.hp` under `CPLUS_STL_SOURCE_ROOT`, no worktree file
changed:

```text
CPLUS_STL_NOHEAP_AUDIT 1 1 FAIL
CPLUS_STL_NOHEAP_AUDIT_HIT /tmp/compat_policy_negative_root/stdlib/stl/assoc_store.hp:104:static inline void *audit_negative_control(void) { return malloc(8); }
```

exit status 1. The gate is therefore not passing vacuously.

## 6. Hit classification (no hit is hidden)

### 6.1 User-facing C+ modern headers — raw grep hits, all non-calls

| file:line | raw hit text | class |
| --- | --- | --- |
| `stdlib/stl/flat_multimap.hp:1`, `btree_set.hp:1`, `flat_multiset.hp:1`, `swiss_map.hp:1`, `flat_map.hp:1`, `map.hp:1`, `unordered_set.hp:1`, `unordered_map.hp:1`, `set.hp:1`, `flat_set.hp:1`, `hash_map.hp:1`, `multiset.hp:1` | `/* C+ STL extension: ... heap-free DataStack storage). */` | (i-a) prose comment |
| `stdlib/stl/assoc_core.hp:10` | `... no malloc, no` | (i-a) prose comment |
| `stdlib/stl/assoc_core.hp:85`, `:87`, `:89`, `:90`, `:92`, `:94` | `stl_assoc_free_for(s->policy, ...)` | (i-a) identifier; body is policy release, not `free()` |
| `stdlib/stl/assoc_core.hp:190`, `:194`, `:198`, `:199` | `free_slot` | (i-a) local variable name |
| `stdlib/stl/assoc_store.hp:1`, `:4` | `heap-free storage shim ... never from malloc/free` | (i-a) prose comment |
| `stdlib/stl/assoc_store.hp:97` | `static inline void stl_assoc_free_for(...)` | (i-a) identifier; body returns for scope/arena and calls `stl_assoc_ds_release` only |
| `stdlib/cplus_stl/policy.hp:4`, `:6`, `:7`, `:38` | `CTL allocates with malloc/calloc/realloc ... free ... realloc can copy` | (i-a) prose comment in the local CTL-routing shim |
| `stdlib/cplus_stl/policy.hp:60` | `static inline void *cplus_stl_seq_realloc(...)` | (i-a) identifier; body bumps the data stack and `memcpy`s |

**(ii) hits in user-facing headers: ZERO standalone allocator calls.** All 31
raw hits above are non-calls. This is why the gate reports `23 0 PASS` while the
raw grep is noisy — the raw output is reproduced here rather than discarded.

### 6.2 Shared C+ infrastructure — non-call hits after the VM-only fix

| file:line | raw hit | class |
| --- | --- | --- |
| `stdlib/datastack.hp` (several lines) | `realloc` / `frees` / `scope free` in comments; diagnostic strings `"datastack: invalid realloc"`, `"implausible realloc"` | (i-a) prose/string; no allocator call |
| `stdlib/datastack.hp` (several lines) | `stdlib_datastack_realloc` / `stdlib_scratch_op_realloc` / `v.realloc =` | (i-a) identifier/member name; body bumps or copies within the data stack |
| `stdlib/datastack.hp` `stdlib_datastack_release` | pointer subtraction `ds->top -= size` | (i-a) one-store/top-of-stack rewind, not `free()` |
| `stdlib/scoped_mem.hp:2`, `:58` | `no per-object free`, `instead of` | (i-a) prose |
| `stdlib/scoped_mem.hp:253` | `stdlib_slot_ref_free(r, err);` | (i-b) thin additive alias to slot-ref release |
| `stdlib/arena.hp` (several lines) | `free` in comments such as "Monotonic free: no-op"; diagnostic strings `"arena: invalid realloc"`, `"implausible realloc size/ptr"` | (i-a) prose/string; no allocator call |
| `stdlib/arena.hp` (several lines) | `stdlib_arena_realloc` / `stdlib_arena_op_realloc` / `v.realloc =` | (i-a) identifier/member name |

### 6.3 Vendored legacy C — allowed legacy-C backend

| file:line | raw hit | class |
| --- | --- | --- |
| `stdlib/microui/LICENSE:3`, `stdlib/microui/microui.c:4`, `stdlib/microui/microui.h:4`, `stdlib/microui/UPSTREAM_README.md:57` | `free of charge` / `free software` | (i-a) license prose |
| `stdlib/microui/usage.md:24` | `mu_Context *ctx = malloc(sizeof(mu_Context));` | (i-b) real call, vendored plain-C usage doc; legacy C, not a C+ modern header |
| `stdlib/microui/usage.md:133`, `:162`, `stdlib/microui/microui.c:321` | `new row` / `new container` | (i-a) prose/comment |
| `stdlib/microui/microui_sdl3_backend.c:126`, `:128`, `:131`, `:196` | `calloc(1, sizeof(*m))`, `free(m)` | (i-b) real calls in the vendored C SDL3 backend; legacy C, deliberately outside the C+ no-heap scope |

### 6.4 Shared primitives — verified no-heap invariant (fixed)

The checked-allocator spellings reported in earlier snapshots are gone. Both
shared primitives now fail closed instead of falling back to the heap:

- `stdlib/datastack.hp`: `stdlib_datastack_init()` delegates to the VM-only
  `stdlib_datastack_init_vm()`; `stdlib_thread_datastack()` reserves VM once
  and returns a recoverable `STDLIB_FAIL` with a category/code when the
  reservation is refused. `stdlib_datastack_destroy()` releases only VM
  backing. No `cplus_alloc`/`cplus_release` call remains.
- `stdlib/arena.hp`: `stdlib_arena_init()` carves its first block from a
  compiler-managed VM reservation; `stdlib_arena_from_buffer()` embeds the
  header in caller storage whenever it fits and otherwise uses an out-of-band
  VM header. Implicit block growth is refused with `STDLIB_FAIL` and the
  diagnostic `"arena: implicit growth refused; pre-size at init or use
  stdlib_arena_from_buffer"` — no block is ever obtained from an allocator.
  `reset` and `destroy` do not call an allocator.

Both changes are **NEW C+ ONLY API changes**: the C ABI struct tags, field
order, `sizeof`/`alignof` and raw pointers are unchanged, and no C source
was altered. `libc/src/stdlib/datastack_tls.c` keeps its legacy weak
`cplus_release` fallback for plain-C consumers; it is not reachable from the
new C+ paths.

**Verified invariant:** `sh tests/cplus_stl/run_no_heap_root.sh` strips
comments, quoted literals and identifiers and requires **zero** allocator CALL
sites `cplus_alloc|cplus_release|malloc|calloc|realloc|free` in
`stdlib/datastack.hp` and `stdlib/arena.hp`. Its self-tests prove the
detector sees six real calls and ignores prose, strings, identifiers and
member names; a negative control with an injected `malloc(8)` reports a hit
and fails. The honest claim is now "no allocator call is reachable from the
two shared C+ primitives; allocation is a VM reservation or caller storage and
a refused reservation fails closed" — not "the process is heap-free" (legacy
C, C ABI shims and vendored C remain out of scope).

## 7. Gate pointers and snapshot results

| Gate | Command | Result in this worktree snapshot |
| --- | --- | --- |
| New no-heap audit (this note) | `sh tests/cplus_stl/run_no_heap_audit.sh` | `CPLUS_STL_NOHEAP_AUDIT 23 0 PASS` |
| Shared-primitive root audit | `sh tests/cplus_stl/run_no_heap_root.sh` | `NO_HEAP_ROOT 2 0 PASS` |
| Existing STL no-heap gate | `sh tests/cplus_stl/run_no_heap.sh` | `CPLUS_STL_NOHEAP 54 54 0` |
| C ABI gate | `sh tests/cplus_stl/run_abi_compat.sh` | see `docs/abi/ABI_GATE.md`; not re-claimed here |
| C++ source/header gate | `sh tests/cplus_stl/run_cpp_compat.sh` | `CPLUS_STL_CPP 57 15 42` — **not green**: 15 C++ system-header checks pass, 42 C+ example cases fail to compile because no `c+` binary is built in this worktree |
| Opt-in C+ no-heap gate | `sh tests/stdlib/no_heap/run.sh` | `NO_HEAP_TEST 2 1 1` — **not green**: `./build/c+` missing |

A passing gate is evidence for this host, inputs and toolchain, not a proof of
memory safety. No build, emulator, green gate or live-game claim is made here.

## 8. Re-verify

```sh
sh tests/cplus_stl/run_no_heap_audit.sh
sh tests/cplus_stl/run_no_heap_root.sh
sh tests/cplus_stl/run_no_heap.sh
sh tests/cplus_stl/run_abi_compat.sh
sh tests/cplus_stl/run_cpp_compat.sh
sh tests/stdlib/no_heap/run.sh
```
