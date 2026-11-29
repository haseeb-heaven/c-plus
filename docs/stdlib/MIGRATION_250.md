# Stdlib migration 250 — two-family design and E2E gates

**Status: DESIGN / read-only research.** Issue: `haseeb-heaven/c-plus#250` (OPEN).
This document changes no API, no source, and no CI gate. Every later change is one
atomic, ABI-conscious commit under 300 lines; each stage is independently revertable.

## 1. Decision summary

Keep exactly two named families and three allocation lifetimes:

| Family | Home | Allocation domain | Never inherits |
|---|---|---|---|
| Checked C-compatible `_s` | `stdlib/safe/*.h` (C headers, C ABI) | SafeCRT checked heap: host heap + thread-safe live-allocation side table, `RSIZE_MAX_MEM`, generation tags | DataStack rewind; modern `stdlib_allocator` vtable |
| Modern C+ | `stdlib/*.hp` (48 headers) | Owner-selected `stdlib_allocator`; default NULL vtable dispatches to the modern checked heap (`stdlib_alloc`/`cplus_alloc`) | `_s` symbol names or errno contract |
| C ABI wrappers | `libc/include/cplus_libc*.h`, `stdlib/safe/safe_c.h`, `runtime/`, `libc/src/stdlib/datastack_tls.c` | Unchanged raw C symbols; opt-in macro redirection only | Silent redirection of raw `malloc`/`free` |

Lifetime classes: **transient/scope-bound** (Goose-style DataStack), **escaping or
address-stable** (explicit checked heap, arena, or slot pool), and **upstream-owned**
(native library allocations outside C+ control). A pointer into a rewound scope is
never valid after its owner `drop()`.

Clarify the overloaded word heap: `malloc_s` uses the *SafeCRT domain*, while
`stdlib_alloc` uses the *modern checked heap*. They are separate domains with
separate metadata; neither may free the other domain pointer.

## 2. Inventory of current `stdlib/*.hp` APIs (48 headers)

`_s` grep over all `stdlib/*.hp`: **zero callable `_s` names**. The checked family
lives in `.h` files, not `.hp` files. Classes/functions below are representative;
the grouping covers every header exactly once.

| Group | Headers | Representative APIs | Classification |
|---|---|---|---|
| Allocator plumbing (10) | `alloc_iface.hp`, `alloc_policy.hp`, `error.hp`, `allocator.hp`, `view_lifetime.hp`, `lifetime_adapt.hp`, `gsl_adapt.hp`, `ctl_span.hp`, `no_heap.hp`, `scoped_mem.hp` | `stdlib_allocator`, `stdlib_allocate/reallocate/deallocate/reset`, `stdlib_heap_allocator`, `stdlib_alloc/size/generation`, `stdlib_count_size_overflow`, `alloc_fail_scope`, `stdlib_view_retire_range`, `stdlib_scoped_scope` | Modern core; domain gatekeepers. No `_s` symbols |
| Goose-style transient (2) | `datastack.hp`, `cplus_stack.hp` | `stdlib_datastack_alloc/realloc/release`, `stdlib_thread_datastack`, `stdlib_scratch_enter/leave`, `stdlib_scratch_scope`, `stdlib_scratch_allocator`, `goose_scope`, `goose_alloc` | Modern, transient DataStack; opt-in today |
| Explicit stable/escaping (2) | `arena.hp`, `mempool.hp` | `stdlib_arena_init/alloc/realloc/do_reset/destroy`, `stdlib_arena_handle`, `stdlib_mem_pool_init/alloc/release`, `stdlib_slot_ref`, `stdlib_slot_pool_scope` | Modern, explicit non-rewinding domains |
| RAII text/containers/services (15) | `string.hp`, `vector.hp`, `collections.hp`, `memory.hp`, `file.hp`, `io.hp`, `fs.hp`, `time.hp`, `log.hp`, `cli.hp`, `http.hp`, `net.hp`, `web.hp`, `sqldb.hp`, `gameeng.hp` | `string`/`string_view`, `vector`/`slice`/`vec_owner`, `intmap/strmap/deque/list/stack/queue`, `file`, `log_sink`, `http_client`, `connection/listener`, `sqldb_load` | Modern RAII; allocator-aware `string_in`/`vector_in`; owner-bound buffers |
| Modern data/GFX/SFX (19) | `json.hp`, `image.hp`, `video.hp`, `math3d.hp`, `mesh3d.hp`, `scene3d.hp`, `audio.hp`, `graphics.hp`, `window.hp`, `input.hp`, `gui.hp`, `widgets.hp`, `gfx_sdl3.hp`, `gfx_microui.hp`, `gfx_nuklear.hp`, `nuklear_adapt.hp`, `nuklear_cpp.hp`, `thread.hp`, `async.hp` | `json`/`json_builder`/`json_view`, `audio_engine/audio_sound`, `renderer`/`surface`, `cplus_gfx_open/close`, `microui_gui`, `nuklear_gui`, `loop`/`timer`, `mutex`/`guard` | Modern RAII over upstream libs; mixed lifetimes |

Checked `_s` family (13 C headers + opt-in macro layer): `safe_alloc.h`
(`malloc_s/calloc_s/realloc_s/free_s`, `aligned_alloc_s`, `free_checked_s`,
`free_checked_generation_s`, `cplus_safe_alloc_get_meta`, `cplus_safe_ptr_size`,
`cplus_safe_alloc_live_count/bytes`, `cplus_safe_alloc_fail_after/reset`),
`safe_memory.h` (`cplus_memcpy_s`, `memmove_s`, `memset_s`, `memcmp_s`, `memzero_s`),
`safe_string.h` (`cplus_strcpy_s`, `strncpy_s`, `strcat_s`, `strncat_s`, `strnlen_s`,
`strtok_s`), `safe_io.h` (`cplus_fopen_s/fclose_s/fread_s/fwrite_s`),
`safe_format.h` (`cplus_snprintf_s`, `printf_s`, `fprintf_s`, `scanf_s`, `sprintf_s`),
`safe_error.h` (codes, safeclib constraint mode), `safe_diag.h`, `safe_log.h`,
`safe_platform.h`, `safe_runtime.h`, `safe_stats.h`, `safe_except.h`,
`safe_ext_mem.h`, plus `safe_c.h` (opt-in macro map to ordinary C spellings).

## 3. Contracts to preserve (non-negotiable)

1. **C ABI is sacred.** No `sizeof`/`alignof` change to C structs, no new required
   export, no change to raw `malloc`/`free` semantics. `safe_c.h` macros are
   enabled only by explicit include (or `-include`); default C stays raw.
   ABI fingerprint must remain MATCH against `tests/abi/fingerprints/baseline.txt`.
2. **`_s` ownership/error contract.** `malloc_s` over `RSIZE_MAX_MEM` -> NULL +
   `EINVAL`; OOM -> NULL + `ENOMEM`; size 0 -> one tracked byte. `calloc_s` product
   overflow -> NULL + `EOVERFLOW`. `realloc_s` on invalid pointer, oversized
   request, or OOM -> NULL + `EINVAL`/`ENOMEM`, **original owner and block
   untouched**. `free_s(NULL)` no-op; double/invalid free refused; live table and
   generation unchanged on refusal. Recent-free cache bounded at 1024 entries;
   generation helpers exist for reissued addresses. Constraint mode defaults to
   `CPLUS_SAFE_CONSTRAINT_IGNORE`, never silently changed to abort.
3. **DataStack contract.** One `__thread` stack, 256 MiB VM reserve / 1 MiB commit
   defaults (`STDLIB_DATASTACK_RESERVE/COMMIT`), 16-byte slots, bump+commit on
   demand; checked-heap fallback `cplus_alloc(1 << 20)` when VM reservation fails
   and `STDLIB_ALLOC_LIMIT` guards oversized requests. `stdlib_scratch_enter/leave`
   and `stdlib_scratch_scope::drop()` restore `top` in one store, retire views in
   the rewound range, and poison `0xDD` in debug (off under `NDEBUG`). Nested
   scopes remain valid; generation changes only on reset/destroy, which refuses
   stale marks. Exhaustion -> `STDLIB_CATEGORY_RANGE` + `CPLUS_EXIT_BOUNDS`;
   invalid request -> `STDLIB_CATEGORY_INVALID` + `CPLUS_EXIT_UNSUPPORTED`;
   reserve/commit failure -> `STDLIB_CATEGORY_MEMORY` + `CPLUS_EXIT_RESOURCE`.
   `realloc` grows in place only at top of stack, else allocates+copies; non-top
   `release` is a no-op and the scope checkpoint reclaims the region.
4. **`cplus_alloc()` role.** It remains the checked-heap primitive (fatal on
   refusal), not a rewinding allocator. Its intended modern use is the **one-time
   per-thread backing reservation** behind `stdlib_thread_datastack()` and arena
   blocks; transient objects come from `stdlib_scratch_allocator()`, not from a
   per-object `cplus_alloc()` that is later silently rewound.
5. **Upstream allocations stay upstream.** yyjson document allocations (default
   allocator), miniaudio internal buffers, and SDL-owned surfaces/renderers are
   outside C+ allocator control. Document them as `UPSTREAM_MALLOC`; never claim
   they use the DataStack. Byte buffers C+ itself owns (e.g. `json_parse_file`
   input) must be routed through the owning `stdlib_allocator` and freed by the
   same allocator.
6. **No new syntax/keywords.** Routing changes use existing vtable/owner APIs and
   additive allocator-bound factory variants only; each variant keeps the old
   spelling working and requires the ABI gate of stage 0 below.

## 4. Staged E2E plan with exact gates

Common environment for every gate: repo root; `PATH=/usr/bin:/bin:/usr/sbin:/sbin:
`/opt/homebrew/bin`; `SDKROOT` and `CPLUS_CLANG` unset unless a runner sets them
(`tests/abi/run_abi_compat.sh` pins `CPLUS_CLANG=/usr/bin/clang`); `build/c+`
built; bounded `timeout`; failure output captured to a log and printed on fail.
No `|| true`, no disabling a test or warning to pass a gate.

**Stage 0 — baseline / ABI freeze (before any routing change).**

| Gate | Exact command | Required result |
|---|---|---|
| G0-ABI-FP | `sh tools/abi_compare/run.sh compare tests/abi/fingerprints/baseline.txt` | `abi_fp: ABI fingerprint MATCHES baseline (...)`, `abi_fp: diff is empty`; rc 0 |
| G0-ABI-COMPAT | `sh tests/abi/run_abi_compat.sh` | `abi_compat: <N> passed, 0 failed`; rc 0 |
| G0-ABI-LAYOUT | `sh tests/abi/run_abi_layouts.sh` | host/C+ `diff -u` empty; rc 0 |
| G0-BOTH | `sh tests/integration/run_integration.sh` | `integration: ok`; `integration suite: <N> passed, 0 failed`; both `[SAFECRT]` and `[CPLUS-SAFE]` diagnostics; `c+ check` rejection with `expected_diag.txt` substring |

**Stage 1 — family naming and docs (doc-only commit).**

| Gate | Exact command | Required result |
|---|---|---|
| G1-DOC | `sh tests/docs/run_doc_check.sh` | rc 0; links resolve |
| G1-SPLIT | `sh tests/stdlib/run_migration_250.sh docs` (new runner, section 5) | `DOC250 2 2 0`: two family docs exist; grep proves zero `_s` callables in `stdlib/*.hp` |

**Stage 2 — checked `_s` E2E extension.** Extend `tests/integration/app.cp` or add
a sibling fixture; keep all existing scenarios. Required scenarios: invalid
size and `calloc_s` overflow refusal; allocation-refusal injection; `realloc_s`
failure preserving original owner, size, generation and live counts;
`free_checked_s` double/foreign refusal with `CPLUS_SAFE_EINVAL`; checked
string/memory overflow refusal (`ESNOSPC`); checked I/O round trip; live
count/bytes return to baseline. Assert return codes and `errno`, not just exit 0.

| Gate | Exact command | Required result |
|---|---|---|
| G2-SAFE-CRT | `sh tests/crt/run_safecrt_tests.sh` | `safecrt tests: <N> passed, 0 failed` |
| G2-UNIT | `sh tests/crt/unit/run_unit_tests.sh` | `crt unit tests: <N> passed, 0 failed` (includes `test_alloc_metadata_s.c`, `test_calloc_s_overflow_uninit.c`, `test_constraint_mode.c`) |
| G2-FAULT | `sh tests/libc/run_alloc_fault_matrix.sh` | rc 0; injected refusals counted |
| G2-BOTH | `sh tests/integration/run_integration.sh` | same tokens as G0-BOTH, plus new `MIG250_SAFE` scenario lines with zero FAIL |

**Stage 3 — Goose DataStack in the modern transient path.** Switch eligible
transient allocations to `stdlib_scratch_allocator()`/`stdlib_scratch_scope()`
while leaving default containers unchanged; keep the checked heap as fallback.
Required scenarios: nested scopes and correct rewind; exhaustion refusal with
exact category/code; two-thread separation (distinct `top`, no cross-thread
rewind); top-of-stack realloc in place vs non-top copy; non-top `release` no-op;
stale view retired at rewind; debug poison `0xDD` vs `NDEBUG` one-store path;
zero net checked-heap allocations after the one-time per-thread reservation.

| Gate | Exact command | Required result |
|---|---|---|
| G3-DS-DEEP | `sh tests/stdlib/run_deep_tests.sh` | rc 0 in `default`, `release`, `ubsan`; any timeout is SKIP, never PASS |
| G3-SCOPED | `sh tests/stdlib/scoped_mem/run.sh` | `SCOPED_MEM_TEST <cases> <pass> 0` with `SCOPED_MEM 0`, `POISON_TEST 0` (debug and `-DNDEBUG`), `CHAIN_TEST 0`, `GEN_TEST 0`, `ALIGN_TEST 0` |
| G3-NEW | `sh tests/stdlib/run_migration_250.sh datastack` | `MIG250_DS <cases> <pass> 0 <skip>`; each refusal records category+code and resource counts |
| G3-ABI | repeat G0-ABI-FP and G0-ABI-COMPAT | unchanged |

**Stage 4 — JSON owner-routed buffers and view lifetime.** Route C+-owned parse
buffers through the owner allocator; keep yyjson internals reported as
`UPSTREAM_MALLOC`. Required scenarios: parse/build/serialize/free with successful
scope cleanup; nested scopes; malformed input and over-budget depth/length
refusals (`STDLIB_CATEGORY_RANGE`/`CPLUS_EXIT_BOUNDS`, `STDLIB_CATEGORY_INVALID`);
borrowed view read after owner `drop()` is refused by the lifetime registry.

| Gate | Exact command | Required result |
|---|---|---|
| G4-JSON-C | `sh tests/json/run_json_tests.sh` | `json tests: <N> passed, 0 failed` |
| G4-JSON-CP | `sh tests/stdlib/run_deep_tests.sh deep_json` | rc 0 in all three modes |
| G4-NEW | `sh tests/stdlib/run_migration_250.sh json` | `MIG250_JSON <cases> <pass> 0 <skip>`; each case names its allocator domain |

**Stage 5 — GFX headless lifecycle.** `tests/crt/unit/test_gfx_sdl3_lifecycle.c`
uses `CPLUS_GFX_SDL3_SDL_DECLARED` stubs: no display needed. Check create/draw/
present/read/close, idempotent close, failed open cleanup, reference count back to
0, no double-destroy. Real SDL renders are reported separately and skipped with
an explicit reason when `pkg-config sdl3` or a display is absent.

| Gate | Exact command | Required result |
|---|---|---|
| G5-GFX | `sh tests/crt/unit/run_unit_tests.sh` | `crt unit tests: <N> passed, 0 failed`; `gfx_sdl3 lifecycle: 0 failure(s)` in captured output |
| G5-REAL | `sh examples/modern_c_ports/olive_demo/run_sdl.sh` | PASS only with real SDL3 + display; otherwise `BLOCKED reason=NO_SDL3_DISPLAY`, never PASS |

**Stage 6 — SFX/audio null backend.** Use `ma_backend_null`; no physical hardware.
Check handle addresses remain stable across wrapper return, init failure cleanup
(native struct released, `initialized = 0`), play/stop, and `drop()` ordering
(sound/device -> engine -> context), plus exact expected output file.

| Gate | Exact command | Required result |
|---|---|---|
| G6-AUDIO | `sh tests/stdlib/run_stdlib_tests.sh audio` | `C+ stdlib tests: <N> passed, 0 failed, <S> skipped` |
| G6-STABLE | build/run `tests/stdlib/audio_heap_stability.cp` with the C+ driver | output exactly matches `tests/stdlib/audio_heap_stability.expected` (`audio-heap-stable 1`, `audio-heap-dropped 1`, `audio-heap-accounting 1`) |
| G6-NEW | `sh tests/stdlib/run_migration_250.sh audio` | `MIG250_SFX <cases> <pass> 0 <skip>`; miniaudio-internal allocations tagged `UPSTREAM_MALLOC` |

**Stage 7 — aggregate runner and honest reporting.** Add one repository-native
runner `tests/stdlib/run_migration_250.sh` that invokes G0-G6 in order and prints:

```
MIGRATION250 <stage> <cases> <pass> <fail> <skip>
GATE <id> RC <rc> CMD <exact command> LOG <captured-output path>
BLOCKED <id> <reason>       # skipped or unavailable route, never counted as PASS
MIGRATION250_TOTAL <cases> <pass> <fail> <skip>
```

Exit 0 only when `fail = 0`; a `BLOCKED` component is listed with its exact
reason. The report records the environment (`PATH`, compiler version, arch/OS),
exact commands, pass/fail counts, and captured failure output. Passing tests are
evidence only for the exercised paths, not a blanket memory-safety claim.

## 5. External-tool disposition (do not wire without proof)

- `TesterArmy e2e`: hosted service winding down / new sign-ups closed; public
  `e2e` docs target web, iOS, Android. No documented C+ compiler/runtime CLI
  integration -> `BLOCKED reason=NO_CPLUS_INTEGRATION`.
- `OpenQodex testing framework JSE`: OpenQodex is documented as code review and
  code graph (TS/TSX/JS/Python/Go/Ruby/Java, no C/C++); `JSE` unresolved from
  request or repo -> `BLOCKED reason=TOOL_IDENTITY_UNRESOLVED`. May be used only as
  supplementary review for supported JS/TS files, never as the C+ E2E runner.
- Any future integration must execute the G0-G6 scenarios and emit the same gate
  tokens before it may be reported as passing.

## 6. Acceptance mapping

| Issue acceptance item | Gate(s) |
|---|---|
| Two families clearly named and documented | G1-DOC, G1-SPLIT |
| Modern transient path uses DataStack with tested boundaries | G3-DS-DEEP, G3-SCOPED, G3-NEW |
| Escaping/stable values use checked heap / arena / pool | G3-NEW, G6-STABLE, section 3.3-3.4 |
| `_s` stays checked-heap, never rewound | G2-*, G3-ABI |
| E2E covers JSON, GFX, SFX and `_s`, records unsupported routes | G4-*, G5-*, G6-*, stage 7 runner report |
| No unsupported claims | section 5, stage 7 reporting rules |

**Non-claims:** no Goose-equivalence, no Rust/Fil-C equivalence, no proof of
pointer provenance or full memory safety, no claim that upstream allocator calls
are C+-controlled, and no live-game/runtime success inferred from a build alone.
# Issue #250 migration overview — the two library models

C+ ships **two additive library layers**. They solve different problems, so pick
the one that fits the code you own rather than treating them as successive steps
of one rewrite. This page is the overview; the linked documents hold the
authoritative contracts and tables.

| | CHECKED `_s` layer | MODERN Goose-style C+ layer |
| --- | --- | --- |
| Source shape | Plain C headers and wrappers under `stdlib/safe/` | C+ `.hp` modules under `stdlib/` |
| ABI | Exported C ABI unchanged: layouts, signatures and legacy symbols stay as-is | C+ types and `drop()` in source you own; metadata stays out-of-band |
| Memory | Checked heap plus a live-allocation table; capacity proven at each call | Arena-first: VM data stacks, arenas and slot pools; one-store release, no per-object malloc on the hot path |
| Failure | Refusal with a C constraint-violation code (for example `ESNOSPC 406`) | Recoverable `error*` status; stale handles refused |
| Mechanism | Direct `_s` symbols and `safe_c.h` source macros | RAII `drop()`, scoped scratch and generation-tagged handles |

## 1. CHECKED `_s` — harden C without moving the ABI

This layer keeps ordinary C call shapes. Include
[`stdlib/safe/safe_c.h`](../../stdlib/safe/safe_c.h) first (or force-include it)
to map ordinary spellings in one translation unit, then link
`build/safe/libcplus_safecrt.a` plus `build/libc/libcplus_hardened.a`.
Precompiled archives that call `malloc`, `memcpy` or `printf` are untouched.

- `*_s_auto` helpers add a proven-capacity argument through a source macro:
  ABI-preserving **at the call site**, not link-time interposition.
- Annex K spellings such as `printf_s`, `scanf_s` and `fopen_s` are **not**
  exported under those names; keep the legacy symbol at a public C boundary.
- The machine-readable catalog is `safeSAbiCatalog` in
  [`compiler/Analysis/libc_contracts.json`](../../compiler/Analysis/libc_contracts.json).
  Read the decision table in
  [`SAFE_S_COMPATIBILITY_MATRIX.md`](../../docs/SAFE_S_COMPATIBILITY_MATRIX.md)
  and the two dedicated guides
  [`SAFE_S_ABI_PRESERVING.md`](../../docs/SAFE_S_ABI_PRESERVING.md) and
  [`SAFE_S_NON_ABI_PRESERVING.md`](../../docs/SAFE_S_NON_ABI_PRESERVING.md)
  before changing a call site.

## 2. MODERN — Goose-style C+ for source you own

This layer is a typed, RAII wrapper surface written in C+ itself. Its API is
indexed in [`STDLIB.md`](../../docs/STDLIB.md); ownership and cleanup rules are
in [`MODERN_STDLIB.md`](../../docs/MODERN_STDLIB.md) and
[`CORE_PHILOSOPHY.md`](../../docs/CORE_PHILOSOPHY.md).

- [datastack.hp](../../stdlib/datastack.hp),
  [arena.hp](../../stdlib/arena.hp) and
  [mempool.hp](../../stdlib/mempool.hp) provide bump allocation, dynamic
  arenas and stable generation-tagged handles; `drop()` restores a saved stack
  top with one store instead of freeing each object.
- [scoped_mem.hp](../../stdlib/scoped_mem.hp) is the facade; the design and
  its limits are recorded in
  [`SCOPED_MEMORY_DESIGN.md`](SCOPED_MEMORY_DESIGN.md).
- `-DCPLUS_NO_HEAP` plus [no_heap.hp](../../stdlib/no_heap.hp) makes raw
  heap calls a compile-time refusal in C+ source. This is an opt-in policy,
  described honestly in [`NO_HEAP_MODE.md`](NO_HEAP_MODE.md).
- Data stacks and arenas follow ideas from GooseLang; no Goose source was
  copied. Provenance is in
  [`DESIGN_PROVENANCE.md`](../../docs/DESIGN_PROVENANCE.md).

## 3. When to use each

| Situation | Model | Why |
| --- | --- | --- |
| Existing C source, an exported C API, or a precompiled `.a` | CHECKED `_s` | Call shape, layouts and legacy symbols stay unchanged |
| A legacy call site whose destination capacity cannot be proven | CHECKED `_s` (strict mode) | Refuse explicitly instead of guessing a capacity at a public boundary |
| New `.cp` code where you own every call site | MODERN | RAII `drop()` and `error*` keep cleanup and failure local |
| Short-lived allocations on a hot path | MODERN | Bump allocate and rewind with one store; no per-object malloc |
| Crossing into C with native handles | MODERN `native()`, CHECKED at the boundary | Keep C+ ergonomics internally and the ordinary C ABI externally |

The layers compose: the modern `.hp` modules sit above the checked libc and
runtime rather than replacing them. This is a choice of layer, not a flag day.

## 4. Migration gates

- [`docs/abi/ABI_GATE.md`](../../docs/abi/ABI_GATE.md) — the fail-closed C ABI
  non-regression gate. Run
  `CPLUS_BIN="$PWD/build/c+" sh tests/compiler/abi_gate/run.sh`
  (runner: [`tests/compiler/abi_gate/run.sh`](../../tests/compiler/abi_gate/run.sh));
  relevant suites include `safe_s_catalog`, `host_abi_purity`, `c_to_cp`
  and `precompiled`.
- [`check_safe_s_catalog.py`](../../tests/compiler/abi_gate/check_safe_s_catalog.py)
  — sync check between the catalog, shipped headers and the three `_s` docs.
- [`tests/stdlib/no_heap/run.sh`](../../tests/stdlib/no_heap/run.sh) —
  end-to-end `NO_HEAP_TEST` verdict for the opt-in C+ no-heap policy.

A passing gate is evidence for the exercised subset on the recorded hosts, not
a memory-safety theorem; see [`LIMITATIONS.md`](../../docs/LIMITATIONS.md).

## 5. Honest scope

- Neither layer is a complete ISO C replacement. The checked layer covers a
  catalogued subset of C calls, and Annex K names are not shipped.
- Signature parity does not prove pointer provenance, lifetime or alias safety,
  and it does not make a checked function equivalent for invalid input.
- "No heap" applies only to opt-in C+ source policy. The checked heap remains
  the backing allocator inside the libraries, and ordinary C keeps
  `malloc`/`free`.
- No Rust, Fil-C or Goose equivalence and no 100% memory-safety claim is made;
  numbers are host-specific measurements, not guarantees.
- Repository guardrails still apply: C ABI sacred, no new features or keywords,
  no silenced warnings or tests, small atomic commits — see
  [`AGENTS.md`](../../AGENTS.md).
