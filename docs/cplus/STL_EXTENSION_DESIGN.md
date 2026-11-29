# C+ STL extension — authoritative design

**Status: DESIGN ONLY.** This document specifies the extension; it changes no
compiler, header, test or golden file. Branch `stl_design`, base `a0b44b5e`.
Author: Haseeb Heaven <haseeb_heaven@yahoo.com>.

## 1. Decision: what "C++ syntax preserved" can honestly mean

C+ is C17 plus four additions (`resource struct`, `class`, `managed`, `owned`);
its driver lowers C+ text to C and hands it to Clang. It has **no C++ templates,
no namespaces, no `std::`, and no C++ standard headers**. Compilers are built
with LibTooling, but `grep -i template compiler/` finds nothing in the
language implementation. Therefore literal `std::vector<int, arena>` is
**not implementable by a header** and is not supported. "Preserved" means the
C++-shaped *surface* already used by `stdlib/*.hp`: type nouns, constructor-like
construction, and STL-style method names, implemented as C structs, inline
functions and preprocessor aliases. Memory-policy arguments are **macro
arguments**, not language template parameters. Standard C++ headers
(`<vector>`, `<map>`, …) are **not modified, vendored, or shadowed**.

### 1.1 Measured feasibility probes

Probes ran from the checkout root with `build-alpha/c+ build --default
--no-werror --sanitize=none`. (`--no-werror` is needed because
`stdlib/vector.hp:444` already emits a CPLUS-LIFETIME warning in this build;
the warning was not silenced or fixed here.)

| Probe source | Result | Verdict |
| --- | --- | --- |
| `#include <vector>` + `std::vector<int, arena> v;` | `fatal error: 'vector' file not found` | REJECT: no C++ std headers |
| `namespace cplus { }` + `cplus::vector<int, arena> v;` | `unknown type name 'namespace'`, `expected ';' after expression` | REJECT: no namespaces / `::` semantics |
| `vector<int> v = vector<int>();` | `error: expected identifier or '('`, at `<` | REJECT: no angle-bracket templates |
| `#define Vec(T, P) Vec_##T##_##P`; `Vec(int, arena) v; v.n = 1;` | build + run, rc 0 | ACCEPT: macro alias works |
| Variadic dispatch `#define Vec(...) …`; `Vec(int)` and `Vec(int, arena)` | build + run, rc 0 | ACCEPT: one/two-arg forms can coexist |
| Macro-aliased `v.push(&v, 1)` | `no member named 'push' in 'struct Vec_int_arena'` | LIMIT: method sugar needs a spelled class declaration |
| `Vec(int, arena) v = Vec(int, arena)();` | `unexpected type name 'Vec_int_arena': expected expression` | LIMIT: macro aliases have no ctor sugar |
| `#define Vec(T,P) vector`; `Vec(int, arena) v = vector(); v.push_back(1);` | `no member named 'push_back' in 'struct vector'` + macro redefinition warning | LIMIT: existing `Vec(T)` at `stdlib/vector.hp:680` must not be clobbered |

These results agree with `docs/LANGUAGE.md`: method-call sugar is resolved from
simple declarations such as `Counter p;` — "no type inference or overload
resolution". C+ lowers source **before** the C preprocessor, so macro bodies
cannot emit `class`/`resource struct`; they emit plain C structs and static
inline helpers (the approach already documented at `stdlib/vector.hp:483-489`
and demonstrated by `examples/cplus_syntax/C+_007_GenericViews.cp`).

## 2. Supported syntax contract

The compatibility layer is an additive C+ header, proposed as
`stdlib/stl_compat.hp` (not present in this doc-only commit). It includes the
existing `stdlib/*.hp` containers and CTL-backed shims, then publishes a new
macro family `Stl*` so it cannot collide with the existing `Vec(T)`,
`Vec_push(T,v,x)` or CTL's `#define len(a)` (`third_party/ctl/ctl/ctl.h:21`).

```c
#include "stdlib/stl_compat.hp"
StlVec(int, arena) v;                 /* macro -> plain-C typedef, no ctor sugar */
StlInit(StlVec, int, arena, &v);      /* factory, returns int status (0 = OK)   */
Stl_push(StlVec, int, arena, &v, 7);  /* convenience alias; also push_back      */
int out = 0;
Stl_get(StlVec, int, arena, &v, 0, &out);
size_t n = Stl_len(StlVec, int, arena, &v);
Stl_drop(StlVec, int, arena, &v);     /* idempotent; scope also reclaims        */
```

The existing APIs (`push_back`, `pop_back`, `size`, `empty`, `insert`,
`erase`, `clear`, `at`, `view`, `drop`, …) keep their current names,
receiver order and status conventions; every convenience method is a thin
alias, never a replacement. Where a caller spells a concrete class name
directly (e.g. `vector v = vector(); v.push_back(1);`), ordinary C+ method
sugar continues to work exactly as today. Convenience names map as follows:
`push`→`push_back`, `pop`→`pop_back(out)`, `add`→`insert(end)`,
`remove`→`erase`, `contains`→status lookup, `len`→`size`,
`is_empty`→`size()==0`, `is_full`→capacity probe, `first`/`last`→
checked `at(0)`/`at(size-1)`, `find`→indexed search with out-index,
`peek`→`at` without removal, `set`/`get`→`at_checked`-style status
calls. All mutators return `int` (0 OK, -1 refused) and write results through
out-parameters; no exceptions, no GC.

## 3. Memory policies (macro arguments only — no new keywords)

| Token | Backing | Growth without moving elements | Reclamation | Refusal path |
| --- | --- | --- | --- | --- |
| `arena` | `stdlib_arena` block chain; out-of-band handle + generation | append a new block; old element addresses stay valid | `stdlib_arena_do_reset` (O(1)), stale handles fail closed | `error*` + `STDLIB_FAIL` |
| `stack` | caller-owned fixed buffer / C array in the declaring scope | none: `is_full` is authoritative and growth is refused | scope exit; no allocator | compile-time capacity / status -1 |
| `data_stack` | thread-local **VM reservation** via `stdlib_datastack_init_vm` | segmented bumps + stable slot refs; never `realloc` a live block | scope mark restore, one store | refuse on exhaustion or failed VM reservation |
| `scope` | C+ RAII `stdlib_scoped_scope` owning one of the above | inherits the owned policy | `drop()` restores saved top in one store; generation mismatch refuses | status -1, no partial release |

Hard rule: the extension itself contains **no** `malloc`, `calloc`,
`realloc`, `free`, checked-heap allocator call, or GC. `data_stack` must
call the VM path directly: the current `stdlib_thread_datastack`
(`stdlib/datastack.hp:256-263`) prefers VM but falls back to a checked-heap
buffer; that fallback is **forbidden** for these containers — a failed
reservation returns `STDLIB_FAIL`. The existing C ABI shim
(`examples/cplus_syntax/ctl_datastack_shim.cp`) shows the compatible pattern:
map raw CTL allocation macros to `stdlib_datastack_alloc`, make `free` a
no-op, and reclaim by one scope rewind. CTL headers stay pinned and unchanged;
`third_party/ctl` is not edited. Metadata (generation, policy id, capacity)
lives out-of-band in the C+ wrapper; the layout of `vector`, `string`,
`stdlib_arena` and `stdlib_datastack` is never changed.

Honest boundary: this is a policy for the extension, not a claim that the
whole process is heap-free. Precompiled C libraries, the ordinary C ABI and
legacy C mode keep their allocators. No live-game or production claim follows
from these gates.

## 4. 27-row mapping: old C++ reference syntax → supported C+ syntax

The left column is a *reference spelling* (it does not compile in C+); the
right column is the macro-alias form that does. CTL-only types use their
closest C++ analogue or "no std equivalent".

| # | Old C++ syntax (reference) | New C+ syntax | Backing |
| --- | --- | --- | --- |
| 1 | `std::vector<int>` | `StlVec(int, arena)` | CTL vector / C+ vector |
| 2 | `std::string` | `StlStr(scope)` | CTL string / C+ string |
| 3 | `std::deque<int>` | `StlDeque(int, data_stack)` | CTL deque |
| 4 | `std::forward_list<int>` | `StlFwdList(int, arena)` | CTL forward_list |
| 5 | `std::list<int>` | `StlList(int, arena)` | CTL list |
| 6 | `std::set<int>` | `StlSet(int, scope)` | CTL set |
| 7 | `std::map<int,int>` | `StlMap(int, int, scope)` | CTL map |
| 8 | `std::unordered_set<int>` | `StlUSet(int, arena)` | CTL unordered_set |
| 9 | `std::unordered_map<int,int>` | `StlUMap(int, int, arena)` | CTL unordered_map |
| 10 | `std::stack<int>` | `StlStack(int, data_stack)` | CTL stack |
| 11 | `std::queue<int>` | `StlQueue(int, data_stack)` | CTL queue |
| 12 | `std::priority_queue<int>` | `StlPriorityQueue(int, arena, cmp)` | CTL priority_queue |
| 13 | `std::array<int,8>` | `StlArray(int, 8, stack)` | CTL array |
| 14 | `std::span<int>` | `StlSpan(int)` (borrowed only) | CTL span / `stdlib/ctl_span.hp` |
| 15 | `std::vector<bool>` | `StlBVector(data_stack)` | CTL bvector |
| 16 | `std::inplace_vector<int,8>` | `StlInplaceVector(int, 8)` | CTL inplace_vector |
| 17 | no std equivalent (ordered B-tree) | `StlBTreeSet(int, scope)` | CTL btree_set |
| 18 | `std::flat_set<int>` | `StlFlatSet(int, arena)` | CTL flat_set |
| 19 | `std::flat_map<int,int>` | `StlFlatMap(int, int, arena)` | CTL flat_map |
| 20 | `std::flat_multiset<int>` | `StlFlatMultiSet(int, arena)` | CTL flat_multiset |
| 21 | `std::flat_multimap<int,int>` | `StlFlatMultiMap(int, int, arena)` | CTL flat_multimap |
| 22 | no std equivalent (stable slots) | `StlHive(int, data_stack)` | CTL hive |
| 23 | no std equivalent (auto-hash) | `StlHashmap(int, int, arena)` | CTL hashmap |
| 24 | no std equivalent (Swiss table) | `StlSwisstable(int, int, arena)` | CTL swisstable |
| 25 | `std::string_view` (variant) | `StlStrV(scope)` (borrowed only) | CTL strv |
| 26 | no std equivalent (generic node) | `StlGeneric(int, arena)` | CTL generic |
| 27 | no std equivalent (numeric range) | `StlNumeric(scope)` (stateless helpers) | CTL numeric |

The 27 rows are exactly the 27 CTL container headers under
`third_party/ctl/ctl/` after excluding `ctl.h` and `algorithm.h`; this is
the specified coverage set. Acceptance is per row, not for the family as a
whole: a row that cannot meet §3 is recorded `DEFER`, never silently claimed.

## 5. Acceptance gates (all must be executed, none assumed)

| Gate | Command / evidence | Pass condition |
| --- | --- | --- |
| G0 syntax reality | Re-run §1.1 probes with `build-alpha/c+` | Reject rows fail with the recorded diagnostics; accept rows rc 0; no "std:: works" claim without a new frontend |
| G1 per-container | 27 examples built with `c+ <file> --default --sanitize=none`, golden stdout compared | 27/27 build + run; each exercises its row's type and policy |
| G2 legacy API | Tests for `push_back/pop_back/size/empty/insert/erase` on `stdlib/vector.hp` and `collections.hp` | Unchanged results; all 15 convenience aliases covered; status -1 on refusal |
| G3 no-heap | Grep extension sources for allocator-call spellings plus build with `-DCPLUS_NO_HEAP -include stdlib/no_heap.hp` | Zero extension-source allocator calls; build rc 0; VM-refusal simulation returns `STDLIB_FAIL` with no heap fallback |
| G4 no element moves | Address-stability test: record element addresses, grow to 10k elements, compare | 0 moved addresses for `arena`, `data_stack`, `scope`; `stack` refuses when full |
| G5 scope reclamation | Nested scopes, stale handle after rewind, generation mismatch | Saved top restored by one store; stale access refused; no double drop |
| G6 ABI | `_Static_assert` on `sizeof`/`alignof` of existing C structs before/after | No layout change; metadata out-of-band only |
| G7 regression | `sh tests/cplus_syntax/run_ctl.sh`; `CPLUS_CC=/usr/bin/clang sh tests/ctl/run_ctl_tests.sh` | `CPLUS_SYNTAX_CTL 5 5 0` and `ctl tests: 11 passed, 0 failed` |
| G8 honesty | Review this document against `docs/stdlib/CTL_ADOPTION_MATRIX.md` §7 and `docs/stdlib/NO_HEAP_MODE.md` | No blanket CTL-safety, heap-free-process, compiler-change, or live-game claim |

Benchmarks, if added later, must be end-to-end with a volatile/blackbox sink
so dead-code elimination cannot inflate results (repo guardrail). No warning,
diagnostic or test may be disabled to satisfy a gate; fix the root cause.

## 6. Out of scope

No C++ frontend, no `namespace`, no real templates, no edits to C++ standard
headers, no edits to `third_party/`, no ABI layout changes, no raw game or
platform offsets. Making the literal `std::vector<int, arena>` spelling work
requires a separate compiler project and is explicitly **not** claimed here.
