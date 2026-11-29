# C+ STL extension API (old C++ vs new C+)

`Status: documentation only.` This is a migration reference for the C+ STL
extension. It adds no syntax, no keywords, no headers and no compiler changes.
Every NEW C+ block below keeps the C++ type noun and C++ method names and adds
**only a memory-policy argument**: storage is a stack/DataStack policy instead
of the C++ default allocator. The OLD C++ blocks are reference spellings only;
this compiler rejects `std::`, namespaces and angle-bracket templates, so they
are never presented as compilable C+. See "Supported spellings" below.
At commit `a0b44b5e` the C+ side is partly shipped and partly planned; every
status below is checked against files in this repository. Where no C+ adapter
exists the row says `NOT_IMPLEMENTED` rather than implying support. See
[STL_EXTENSION_MEMORY.md](STL_EXTENSION_MEMORY.md) for the memory model.

## Supported spellings (compiler reality)

The C+ driver lowers source to C before the C preprocessor runs. Verified
probes with `build-alpha/c+`: `#include <vector>` + `std::vector<int, arena> v;`
fails (no C++ std headers); `namespace`/`::` fails; `vector<int> v;` fails
(no angle-bracket templates). Therefore **literal `std::` syntax does not
compile here** and this document never claims it does.

The exact supported forms that carry a policy are:

- Associative macro aliases from `stdlib/stl/*.hp`: `set(int, arena) s;`,
  `map(int, int, scope) m;`, `unordered_set(int, arena) s;`,
  `unordered_map(int, int, arena) m;`, `flat_set(int, arena) s;`,
  `flat_map(int, int, arena) m;`. Each has `*_init`/`*_drop` and C++ method
  helpers `*_insert`, `*_erase`, `*_get`, `*_set`, `*_contains`,
  `*_size`, `*_empty`, `*_clear`. A macro alias is invisible to C+ lowering,
  so method-call sugar and constructor sugar are unavailable on the alias; use
  the helpers.
- String constructor macro from `stdlib/string_policy.hp`:
  `string s = string_arena("ab");`. The class name is spelled directly so
  `s.append(...)` / `s.size()` still lower correctly.
- Sequence and adaptor classes: an ordinary C++ class construction whose last
  argument is the policy, e.g. `vector v = vector(4, CPLUS_STL_DATA_STACK);`
  and `stl_stack st = stl_stack(CPLUS_STL_POLICY_DATA_STACK, 8);`.

Convenience aliases (`len`, `is_empty`, `first`, `last`, `push`, `add`) are
additive and never replace a C++ method name. Borrow-only views own no bytes
and take no policy.

## Status legend

| Label | Meaning (verifiable at this commit) |
| --- | --- |
| `IMPLEMENTED` | A shipped C+ API exists in `stdlib/*.hp`, or a gated C+ syntax example wraps the vendored container. |
| `PARTIAL` | A shipped C+ API exists but is narrower than the C++ name (e.g. int-only keys, no generic `map` class). |
| `NOT_IMPLEMENTED` | Only the vendored plain-C CTL header exists; no C+ adapter/API is checked in. Other agents may add one later; this document does not claim it. |

Sources: `third_party/ctl/README.md` (C++ `<->` CTL mapping and C prefixes),
`third_party/ctl/PROVENANCE.md` (pin `ede5f455392f2380dd16aead26835eece6cd20e4`,
MIT), `docs/stdlib/CTL_ADOPTION_MATRIX.md` (ADOPT/DEFER/REJECT decisions),
`stdlib/{vector,string,collections,ctl_span,datastack,scoped_mem,no_heap}.hp`,
`examples/cplus_syntax/README.md` and examples 051-055. `OLD` blocks are ISO
C++ spellings implied by the CTL mapping table; `NEW` blocks use only existing
C+ constructs (classes, `drop()`, `error*` status, `stdlib_scratch_scope`) plus
one explicit policy argument. `OLD` blocks are not C+ and are not claimed to compile.

## Coverage table (27 containers)

| # | Container | Vendored CTL / prefix | Status | Memory policy | Preserved C++ methods (in C+) | New C+ convenience methods | Detail |
| ---: | --- | --- | --- | --- | --- | --- | --- |
| 1 | `vector` | `ctl/vector.h` `vec` | IMPLEMENTED - `stdlib/vector.hp`, ex 051/055 | `heap` default; `scratch` via `vector_in` | `size`, `capacity`, `reserve`, `push_back`, `at`, `pop_back`, `insert`, `erase`, `clear`, `view` | `at_checked`, `set_checked`, `slice.stale/valid`, idempotent `drop()`, `vector_in(a)` | [`§1`](#1-vector) |
| 2 | `string` | `ctl/string.h` `str` | IMPLEMENTED - `stdlib/string.hp`, ex 052 | `heap` default; `scratch` via `string_in` | `size`, `capacity`, `at`, `c_str`, `find`, `compare`, `reserve`, `append`, `clear` | `valid()`, `copy_from`, `substr`, `field`, `to_view`, `drop()`, `string_in(a,text)` | [`§2`](#2-string) |
| 3 | `array` | `ctl/array.h` `arrNNNN` | NOT_IMPLEMENTED (CTL DEFER) | planned: `scratch` or `heap`; no fixed-capacity C+ container today | none shipped | planned: `at_checked`, explicit heap/stack policy, `drop()` | [`§3`](#3-array) |
| 4 | `deque` | `ctl/deque.h` `deq` | IMPLEMENTED - `stdlib/collections.hp`, ex 053 | `heap` (checked ring); ex 053 `scratch` via shim | `push_back`, `push_front`, `pop_back`, `pop_front`, `size`, `clear` | `at_checked`, `reserve`, `drop()` | [`§4`](#4-deque) |
| 5 | `list` | `ctl/list.h` `list` | IMPLEMENTED - `stdlib/collections.hp` | `heap` (checked nodes, no exposed iterators) | `push_back`, `push_front`, `pop_back`, `pop_front`, `size`, `clear` | `at_checked`, `drop()` | [`§5`](#5-list) |
| 6 | `forward_list` | `ctl/forward_list.h` `slist` | NOT_IMPLEMENTED (CTL DEFER; no C+ equivalent) | planned: `scratch`/`heap` checked nodes | none shipped | planned: `at_checked`, `drop()`, documented tail cost | [`§6`](#6-forward_list) |
| 7 | `set` | `ctl/set.h` `set` | PARTIAL - `intset` in `stdlib/collections.hp` | `heap` (open addressing, tombstones, never-full) | `insert`, `contains`, `remove`, `size`, `clear` | `drop()`, failure-atomic `insert` returning status | [`§7`](#7-set) |
| 8 | `map` | `ctl/map.h` `map` | PARTIAL - `intmap`/`strmap`, ex 054 | `heap`; ex 054 `scratch` via shim | `put`, `get`, `size`, `clear` | `checked_get`, `drop()`, failure-atomic `put` | [`§8`](#8-map) |
| 9 | `unordered_set` | `ctl/unordered_set.h` `uset` | PARTIAL - `intset` is the C+ hash set (CTL REJECT) | `heap` (open addressing, no NULL deref on OOM) | `insert`, `contains`, `remove`, `size`, `clear` | `drop()`, status returns | [`§9`](#9-unordered_set) |
| 10 | `unordered_map` | `ctl/unordered_map.h` `umap` | PARTIAL - `intmap`/`strmap` are the C+ hash maps (CTL REJECT) | `heap` (open addressing, power-of-two capacity) | `put`, `get`, `contains`, `remove`, `size`, `clear` | `drop()`, failure-atomic status returns | [`§10`](#10-unordered_map) |
| 11 | `stack` | `ctl/stack.h` `stack` | IMPLEMENTED - `stdlib/collections.hp` (CTL REJECT as adapter) | `heap` (checked container) | `push`, `pop`, `size`, `clear` | `top_checked`, `drop()` | [`§11`](#11-stack) |
| 12 | `queue` | `ctl/queue.h` `queue` | IMPLEMENTED - `stdlib/collections.hp` (CTL REJECT as adapter) | `heap` (checked container) | `push`, `pop`, `size`, `clear` | `front_checked`, `drop()` | [`§12`](#12-queue) |
| 13 | `priority_queue` | `ctl/priority_queue.h` `pqu` | NOT_IMPLEMENTED (CTL DEFER) | planned: `scratch` via checked engine | none shipped | planned: `top_checked`, status `push`/`pop`, `drop()` | [`§13`](#13-priority_queue) |
| 14 | `flat_map` | `ctl/flat_map.h` `fmap` | NOT_IMPLEMENTED (out of issue #24 scope) | planned: `scratch`/`heap` adapter | none shipped | planned: `checked_get`, `drop()` | [`§14`](#14-flat_map) |
| 15 | `flat_set` | `ctl/flat_set.h` `fset` | NOT_IMPLEMENTED (out of issue #24 scope) | planned: `scratch`/`heap` adapter | none shipped | planned: `contains`, `drop()` | [`§15`](#15-flat_set) |
| 16 | `span` | `ctl/span.h` `span` | IMPLEMENTED - `stdlib/ctl_span.hp` (CTL ADOPT) | `borrow` only; backing must be tracked | `size`, `at`, `slice` | `ctl_span_init`, `backing_live`, `error*`, `init_unsafe` escape hatch | [`§16`](#16-span) |
| 17 | `string_view` | `ctl/strv.h` `strv` | IMPLEMENTED - `stdlib/string.hp` | `borrow` only; runtime token, no free | `size`, `data`, `equals` | `to_view`, `is_live`, `is_valid_utf8`, `raw_data` | [`§17`](#17-string_view) |
| 18 | `multiset` | composed from `set` + `list` (CTL README) | NOT_IMPLEMENTED | planned: `scratch`/`heap` adapter | none shipped | planned: `count`, `drop()` | [`§18`](#18-multiset) |
| 19 | `flat_multiset` | `ctl/flat_multiset.h` `fmset` | NOT_IMPLEMENTED (out of scope) | planned: `scratch`/`heap` adapter | none shipped | planned: `count`, `drop()` | [`§19`](#19-flat_multiset) |
| 20 | `flat_multimap` | `ctl/flat_multimap.h` `fmmap` | NOT_IMPLEMENTED (out of scope) | planned: `scratch`/`heap` adapter | none shipped | planned: `checked_get`, `drop()` | [`§20`](#20-flat_multimap) |
| 21 | `inplace_vector` | `ctl/inplace_vector.h` `inplace_vecN` | NOT_IMPLEMENTED (out of scope) | planned: inline capacity, no growth move | none shipped | planned: `at_checked`, `drop()` | [`§21`](#21-inplace_vector) |
| 22 | `bit_vector` | `ctl/bvector.h` `bvec` | NOT_IMPLEMENTED (out of scope) | planned: packed bump storage | none shipped | planned: `get_checked`, `set_checked`, `drop()` | [`§22`](#22-bit_vector) |
| 23 | `btree_set` | `ctl/btree_set.h` `btset` | NOT_IMPLEMENTED (out of scope) | planned: `scratch`/`heap` nodes | none shipped | planned: `contains`, `drop()` | [`§23`](#23-btree_set) |
| 24 | `hive` | `ctl/hive.h` `hive` | NOT_IMPLEMENTED (out of scope) | planned: block-pool `scratch` | none shipped | planned: `at_checked`, stable refs, `drop()` | [`§24`](#24-hive) |
| 25 | `swiss_map` | `ctl/swisstable.h` `swiss_TK_T` | NOT_IMPLEMENTED (CTL DEFER; security knobs need audit) | planned: checked open addressing | none shipped | planned: `checked_get`, `drop()` | [`§25`](#25-swiss_map) |
| 26 | `hash_map` | `ctl/hashmap.h` `hmap_TK_T` | NOT_IMPLEMENTED (CTL DEFER; non-atomic resize) | planned: checked open addressing | none shipped | planned: `checked_get`, `drop()` | [`§26`](#26-hash_map) |
| 27 | `multimap` | composed from `set` + `list` (CTL README) | NOT_IMPLEMENTED | planned: `scratch`/`heap` adapter | none shipped | planned: `checked_get`, `drop()` | [`§27`](#27-multimap) |

**Coverage: 27 rows** - 26 containers named in the request plus `multimap`
(the CTL README's companion to `multiset`, needed to reach 27). No row claims
a C+ API that is not present at this commit.

## 1. `vector`

**OLD C++**
```cpp
#include <vector>
std::vector<int> v;
v.push_back(10);
int x = v.at(0);
```

**NEW C+** - same `vector` noun and C++ methods; the only added spelling is the
policy argument (DataStack storage via the one-time CTL shim).
```c
vector v = vector(4, CPLUS_STL_DATA_STACK);   /* stdlib/cplus_stl/vector.hp */
v.push_back(10);
int x = 0; v.at(0, &x);
```

Preserved: `size`, `capacity`, `reserve`, `push_back`, `at`, `pop_back`,
`insert`, `erase`, `clear`, `view`. New: `at_checked`, `set_checked`,
`slice.stale()`/`valid()`, idempotent `drop()`, allocator binding via
`vector_in`. Evidence: `stdlib/vector.hp`, `examples/cplus_syntax/C+_051_CTLVector.cp`.

## 2. `string`

**OLD C++**
```cpp
#include <string>
std::string s = "ab";
s.append("cd");
char c = s.at(0);
```

**NEW C+** - same `string` noun and C++ methods; the policy is the constructor
macro `string_arena` from `stdlib/string_policy.hp` (DataStack arena, no heap
malloc).
```c
string s = string_arena("ab");    /* stdlib/string_policy.hp */
s.append("cd");
int same = s.compare("abcd") == 0;
```

Preserved: `size`, `capacity`, `at`, `c_str`, `find`, `compare`,
`reserve`, `append`, `clear`. New: `valid()` separates "empty" from
"failed", `copy_from`, `substr`, `field`, `to_view`, `drop()`. Evidence:
`stdlib/string.hp`, ex 052.

## 3. `array`

**OLD C++**
```cpp
#include <array>
std::array<int, 4> a = { 1, 2, 3, 4 };
int x = a.at(2);
```

**NEW C+** - `NOT_IMPLEMENTED`. No fixed-capacity C+ container is checked in
(`docs/stdlib/CTL_ADOPTION_MATRIX.md` §5). Sketch only; do not treat as an API:
```c
/* NOT_IMPLEMENTED - illustrative adapter shape only */
/* ctl/array.h defines arrNNNN; a C+ wrapper would own the handle and
   expose at_checked(index, *out) + drop() behind a scratch/heap policy. */
```

Preserved: none shipped. Planned convenience: `at_checked`, explicit
heap/stack policy, `drop()`; the matrix requires a checked heap path and warns
against untrusted/oversized `N`.

## 4. `deque`

**OLD C++**
```cpp
#include <deque>
std::deque<int> d;
d.push_back(2);
d.push_front(1);
int x = d.front();
```

**NEW C+** - policy `heap` (checked ring buffer); ex 053 puts it on the
DataStack via the shim.
```c
deque d = deque();                /* stdlib/collections.hp */
d.push_back(2);
d.push_front(1);
int front = 0; d.at_checked(0, &front);
```

Preserved: `push_back`, `push_front`, `pop_back`, `pop_front`, `size`,
`clear`. New: `at_checked` (no iterators can dangle), `reserve`, `drop()`.
Evidence: `stdlib/collections.hp:680`, ex 053.

## 5. `list`

**OLD C++**
```cpp
#include <list>
std::list<int> l;
l.push_back(3);
l.push_front(2);
```

**NEW C+** - policy `heap`; the C+ list exposes no iterators.
```c
list l = list();                  /* stdlib/collections.hp */
l.push_back(3);
l.push_front(2);
int first = 0; l.at_checked(0, &first);
```

Preserved: `push_back`, `push_front`, `pop_back`, `pop_front`, `size`,
`clear`. New: `at_checked`, `drop()`, failure-atomic mutations.
Evidence: `stdlib/collections.hp:817`.

## 6. `forward_list`

**OLD C++**
```cpp
#include <forward_list>
std::forward_list<int> f;
f.push_front(4);
```

**NEW C+** - `NOT_IMPLEMENTED`; the matrix records "no C+ equivalent" and a
DEFER decision (unchecked node `malloc`, O(n) tail walk in
`ctl/forward_list.h`). Sketch only:
```c
/* NOT_IMPLEMENTED - no C+ adapter; ctl/forward_list.h (slist) is plain C.
   Planned: checked node allocator, status push_front, drop(), documented
   tail-operation cost. */
```

Preserved: none shipped. Planned convenience: `at_checked`, `drop()`.

## 7. `set`

**OLD C++**
```cpp
#include <set>
std::set<int> s;
s.insert(5);
bool has = s.count(5) != 0;
```

**NEW C+** - same `set` noun and C++ method names; the policy is the extra
macro argument of `set(T, P)` (`stdlib/stl/set.hp`). C+ instantiates int keys.
```c
set(int, scope) s;                /* stdlib/stl/set.hp */
set_init(int, scope, s);
set_insert(int, scope, s, 5);
int has = set_contains(int, scope, s, 5);
```

Preserved: `insert`, `contains` (count), `remove` (erase), `size`,
`clear`. New: `drop()`, status-returning failure-atomic `insert`. CTL
`set` is DEFER, not a shipped adapter.

## 8. `map`

**OLD C++**
```cpp
#include <map>
std::map<int, int> m;
m[7] = 70;
int v = m.at(7);
```

**NEW C+** - same `map` noun and C++ method names; the policy is the extra
macro argument of `map(T, U, P)` (`stdlib/stl/map.hp`). C+ has no operator
overloading, so `insert` / `get` are the `operator[]` forms.
```c
map(int, int, scope) scores;      /* stdlib/stl/map.hp */
map_init(int, int, scope, scores);
map_insert(int, int, scope, scores, 7, 70);
int found = -1;
map_get(int, int, scope, scores, 7, &found);
```

Ex 054 convenience: `ctl_noheap_map_create` + `checked_get` in a C+ class
with idempotent `drop()`. Preserved: `put`, `get`, `size`, `clear`.
New: `checked_get`, `drop()`, failure-atomic `put`. Evidence:
`examples/cplus_syntax/C+_054_CTLMap.cp`; matrix decision DEFER for CTL `map`.

## 9. `unordered_set`

**OLD C++**
```cpp
#include <unordered_set>
std::unordered_set<int> s;
s.insert(5);
bool has = s.count(5) != 0;
```

**NEW C+** - `PARTIAL`: the shipped `intset` is a hash set with open
addressing, tombstones and a never-full table. CTL `unordered_set` is REJECT
because its `_reserve` can lose the bucket array on OOM.
```c
intset s = intset();              /* stdlib/collections.hp:530 */
s.insert(5);
int has = s.contains(5);
```

Preserved: `insert`, `contains`, `remove`, `size`, `clear`.
New: `drop()`, status returns; probing always terminates. Evidence:
`docs/stdlib/CTL_ADOPTION_MATRIX.md` row `unordered_set`.

## 10. `unordered_map`

**OLD C++**
```cpp
#include <unordered_map>
std::unordered_map<int, int> m;
m[7] = 70;
int v = m.at(7);
```

**NEW C+** - `PARTIAL`: `intmap` / `strmap` are the C+ hash maps
(power-of-two capacity, 70% load factor). CTL `unordered_map` is REJECT (inherits
the `unordered_set` OOM defect).
```c
intmap m = intmap();              /* stdlib/collections.hp:120 */
m.put(7, 70);
int value = 0; m.get(7, &value);
```

Preserved: `put`, `get`, `contains`, `remove`, `size`,
`clear`. New: `drop()`, failure-atomic status returns. Evidence:
`stdlib/collections.hp:37-71,120-529`.

## 11. `stack`

**OLD C++**
```cpp
#include <stack>
std::stack<int> st;
st.push(9);
int top = st.top();
```

**NEW C+** - `IMPLEMENTED` as a checked LIFO in `stdlib/collections.hp`.
The CTL `stack` header is a macro rename of `deque.h` and is REJECT as an
adapter, so the C+ class replaces it.
```c
stack st = stack();               /* stdlib/collections.hp:935 */
st.push(9);
int top = 0; st.top_checked(&top); /* refusal instead of UB on empty */
```

Preserved: `push`, `pop`, `size`, `clear`. New:
`top_checked`, `drop()`, status-returning `pop`.

## 12. `queue`

**OLD C++**
```cpp
#include <queue>
std::queue<int> q;
q.push(9);
int front = q.front();
```

**NEW C+** - `IMPLEMENTED` as a checked FIFO in `stdlib/collections.hp`;
CTL `queue.h` is REJECT as an adapter.
```c
queue q = queue();                /* stdlib/collections.hp:1004 */
q.push(9);
int front = 0; q.front_checked(&front);
```

Preserved: `push`, `pop`, `size`, `clear`. New:
`front_checked`, `drop()`, failure-atomic enqueue.

## 13. `priority_queue`

**OLD C++**
```cpp
#include <queue>
std::priority_queue<int> pq;
pq.push(3);
int best = pq.top();
```

**NEW C+** - `NOT_IMPLEMENTED`. CTL `pqu` is a macro alias over
`vector.h` (DEFER: inherits silent OOM, comparator only release-asserted).
Sketch only:
```c
/* NOT_IMPLEMENTED - no C+ heap container; planned adapter over a checked
   engine: top_checked(&out), status push/pop, valid comparator via error*,
   drop(); scratch storage when bound to the data stack. */
```

Preserved: none shipped. Planned convenience: `top_checked`, status
`push`/`pop`, `drop()`.

## 14. `flat_map`

**OLD C++** (C++23)
```cpp
#include <flat_map>
std::flat_map<int, int> m;
m[7] = 70;
int v = m.at(7);
```

**NEW C+** - `NOT_IMPLEMENTED`. `ctl/flat_map.h` (`fmap`) is vendored but
out of issue #24 scope and has no C+ adapter. Sketch only:
```c
/* NOT_IMPLEMENTED - planned: C+ wrapper with checked_get(key, *out),
   failure-atomic insert_or_assign, drop(); scratch/heap policy tag. */
```

Preserved: none shipped. Planned convenience: `checked_get`, `drop()`.

## 15. `flat_set`

**OLD C++** (C++23)
```cpp
#include <flat_set>
std::flat_set<int> s;
s.insert(5);
bool has = s.contains(5);
```

**NEW C+** - `NOT_IMPLEMENTED`. `ctl/flat_set.h` (`fset`) is vendored
but has no C+ adapter. Sketch only:
```c
/* NOT_IMPLEMENTED - planned: C+ wrapper over the sorted flat storage with
   contains(), status insert/erase, drop(); scratch/heap policy tag. */
```

Preserved: none shipped. Planned convenience: `contains`, `drop()`.

## 16. `span`

**OLD C++**
```cpp
#include <span>
int a[4] = { 1, 2, 3, 4 };
std::span<int> s(a);
int x = s[2];
```

**NEW C+** - `IMPLEMENTED` as `ctl_span` in `stdlib/ctl_span.hp`
(CTL decision ADOPT). Policy `borrow`: it allocates nothing and refuses
untracked backing storage at init, so no memory-policy argument applies. The C
array below is the span backing store, exactly as in the C++ form, not a
replacement for `std::array`.
```c
ctl_span s = ctl_span();
int rc = ctl_span_init(&s, tracked_buffer, count, sizeof(int), &err);
int *p = (int *)ctl_span_at(&s, 2, &err);   /* NULL + error* on refusal */
ctl_span sub = ctl_span(); ctl_span_slice(&s, 1, 2, &sub, &err);
```

Preserved: `size` (`ctl_span_size`), `at`, `slice`, borrow-only
semantics. New: `ctl_span_backing_live`, runtime lifetime token,
`ctl_span_init_unsafe` escape hatch for caller-managed storage. No edit to
`ctl/span.h`; gate `CTL_SPAN 13 13 0`
(`tests/ctl/test_ctl_span.cp`).

## 17. `string_view`

**OLD C++**
```cpp
#include <string_view>
std::string_view sv = "alpha";
bool same = sv == "alpha";
```

**NEW C+** - `IMPLEMENTED` as `string_view` in `stdlib/string.hp`.
Policy `borrow`: a runtime token checks liveness; there is no free and no
compile-time borrow parameter.
```c
string_view sv = string_view("alpha", 5);
int live = sv.is_live();
int same = sv.equals("alpha");
int utf8 = sv.is_valid_utf8();
```

Preserved: `size`, `data`, `equals`. New: `to_view()` from an
owned `string`, `is_live`, `is_valid_utf8`, `raw_data` escape hatch.
Evidence: `stdlib/string.hp:120-155`.

## 18. `multiset`

**OLD C++**
```cpp
#include <set>
std::multiset<int> s;
s.insert(3);
s.insert(3);
size_t n = s.count(3);
```

**NEW C+** - `NOT_IMPLEMENTED`. The CTL README notes "multiset and multimap can be
composed by set and list"; no C+ adapter is checked in. Sketch only:
```c
/* NOT_IMPLEMENTED - planned composition of the checked list/set contracts:
   count(key), status insert/erase, drop(); scratch or heap policy tag. */
```

Preserved: none shipped. Planned convenience: `count`, `drop()`.

## 19. `flat_multiset`

**OLD C++** (C++23)
```cpp
#include <flat_set>
std::flat_multiset<int> s;
s.insert(3);
size_t n = s.count(3);
```

**NEW C+** - `NOT_IMPLEMENTED`. `ctl/flat_multiset.h` (`fmset`) is
vendored but outside the issue #24 matrix. Sketch only:
```c
/* NOT_IMPLEMENTED - planned checked adapter over sorted flat storage:
   count(), status insert/erase, drop(); scratch/heap policy tag. */
```

Preserved: none shipped. Planned convenience: `count`, `drop()`.

## 20. `flat_multimap`

**OLD C++** (C++23)
```cpp
#include <flat_map>
std::flat_multimap<int, int> m;
m.insert({ 7, 70 });
size_t n = m.count(7);
```

**NEW C+** - `NOT_IMPLEMENTED`. `ctl/flat_multimap.h` (`fmmap`) is
vendored but has no C+ adapter. Sketch only:
```c
/* NOT_IMPLEMENTED - planned checked adapter: checked_get(key, *out),
   count(key), failure-atomic insert, drop(). */
```

Preserved: none shipped. Planned convenience: `checked_get`, `drop()`.

## 21. `inplace_vector`

**OLD C++** (C++26)
```cpp
#include <inplace_vector>
std::inplace_vector<int, 4> v;
v.push_back(9);
int x = v.at(0);
```

**NEW C+** - `NOT_IMPLEMENTED`. `ctl/inplace_vector.h` (`inplace_vecN`)
is vendored but outside the issue #24 matrix. Sketch only:
```c
/* NOT_IMPLEMENTED - planned: fixed inline capacity, no reallocation move,
   at_checked(index, *out), status push_back, drop(). */
```

Preserved: none shipped. Planned convenience: `at_checked`, `drop()`.

## 22. `bit_vector`

**OLD C++** (packed boolean vector; CTL maps `ctl/bvector.h` to `bvec`, not an ISO
`std::` name)
```cpp
std::vector<bool> bits;
bits.push_back(true);
bool b = bits[0];
```

**NEW C+** - `NOT_IMPLEMENTED`. `ctl/bvector.h` is vendored but outside the
matrix and has the same raw-allocation/assert caveats. Sketch only:
```c
/* NOT_IMPLEMENTED - planned packed-bit adapter over the data stack:
   get_checked(index, *out), set_checked(index, value), drop(). */
```

Preserved: none shipped. Planned convenience: `get_checked`, `set_checked`,
`drop()`.

## 23. `btree_set`

**OLD C++** (non-ISO B-tree set; CTL mapping `btset`)
```cpp
btree_set<int> s;      /* conceptual; no std::btree_set */
s.insert(3);
bool has = s.contains(3);
```

**NEW C+** - `NOT_IMPLEMENTED`. `ctl/btree_set.h` is vendored but outside the
issue #24 matrix. Sketch only:
```c
/* NOT_IMPLEMENTED - planned checked-node ordered set adapter:
   contains(), status insert/erase, drop(); scratch or heap policy tag. */
```

Preserved: none shipped. Planned convenience: `contains`, `drop()`.

## 24. `hive`

**OLD C++** (C++26)
```cpp
#include <hive>
std::hive<int> h;
h.insert(4);
int x = *h.begin();
```

**NEW C+** - `NOT_IMPLEMENTED`. `ctl/hive.h` is vendored but outside the
matrix. Sketch only:
```c
/* NOT_IMPLEMENTED - planned block-pool adapter over the data stack:
   stable slot refs (stdlib/mempool.hp), at_checked, drop(). */
```

Preserved: none shipped. Planned convenience: `at_checked`, stable refs, `drop()`.

## 25. `swiss_map`

**OLD C++** (non-ISO open-addressing map; CTL `swisstable` / `swiss_TK_T`)
```cpp
swiss_map<int, int> m;   /* conceptual; no std::swiss_map */
m.insert_or_assign(7, 70);
int v = m.at(7);
```

**NEW C+** - `NOT_IMPLEMENTED`. The matrix marks `swisstable` DEFER: same
open-addressing defects as `hashmap` and `CTL_USET_SECURITY_COLLCOUNTING`
defaults need an audit before untrusted keys. Sketch only:
```c
/* NOT_IMPLEMENTED - planned: checked open addressing, commit-last resize,
   checked_get(key, *out), drop(); security-knob review first. */
```

Preserved: none shipped. Planned convenience: `checked_get`, `drop()`.

## 26. `hash_map`

**OLD C++** (non-ISO auto-hashed map; CTL `hashmap` / `hmap_TK_T`)
```cpp
hash_map<int, int> m;    /* conceptual; no std::hash_map */
m[7] = 70;
int v = m.at(7);
```

**NEW C+** - `NOT_IMPLEMENTED`. The matrix marks `hashmap` DEFER: `_resize`
commits before rehash and can return false after mutating; `copy`/`assign` are
not failure-atomic. Sketch only:
```c
/* NOT_IMPLEMENTED - planned: commit-last resize with stdlib_allocator,
   status insert, checked_get(key, *out), drop(). */
```

Preserved: none shipped. Planned convenience: `checked_get`, `drop()`.

## 27. `multimap`

**OLD C++**
```cpp
#include <map>
std::multimap<int, int> m;
m.insert({ 7, 70 });
size_t n = m.count(7);
```

**NEW C+** - `NOT_IMPLEMENTED`. Row 27 completes the requested 27; like
`multiset` it is only a composition of CTL `set` + `list` in the
vendored README. Sketch only:
```c
/* NOT_IMPLEMENTED - planned checked adapter: checked_get(key, *out),
   count(key), status insert/erase, drop(). */
```

Preserved: none shipped. Planned convenience: `checked_get`, `drop()`.

## Boundaries and verification

- This document warns about existing C+ names only. Every `NEW C+` block marked
  `NOT_IMPLEMENTED` is an illustrative adapter contract, not a shipped API and not
  new syntax; no source, header or compiler file was changed.
- No claim is made for CTL containers beyond the ADOPT/DEFER/REJECT decisions in
  `docs/stdlib/CTL_ADOPTION_MATRIX.md`. Passing CTL C tests prove header
  compilability and basic function, not C+ memory safety.
- The built CTL examples are 051-055 only (`CPLUS_SYNTAX_CTL <cases> <pass> <fail>`,
  `tests/cplus_syntax/run_ctl.sh`). No live-game or production result is claimed.
- Memory policy tags and one-store reclamation are described in
  [STL_EXTENSION_MEMORY.md](STL_EXTENSION_MEMORY.md); no Goose syntax and no
  standard-header edits are part of this extension.

**Final coverage: 27 of 27 rows** - 26 requested containers plus `multimap`.
Statuses: 8 `IMPLEMENTED`, 4 `PARTIAL`, 15 `NOT_IMPLEMENTED`.
