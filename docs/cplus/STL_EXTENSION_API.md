# C+ STL extension API (old C++ vs new C+)

This is the executable C+ template surface built on vendored CTL. OLD blocks are
ordinary C++ reference programs compiled by the host C++ toolchain. NEW blocks
are C+ source compiled by `build-alpha/c+`; `std::` and angle brackets are
lowered to concrete C+ classes before C compilation. These types do not modify
or link to ISO C++ standard-library templates.

Include the runtime in C+ programs:

```cpp
#include "cplus/cplus.h"
#include "stdlib/cplus_stl/template_runtime.hp"
```

Policies are `arena`, `stack`, `data_stack` (the default), and `scope`. Owning
objects must be dropped in reverse allocation order within each policy. Views
borrow storage and take no policy. Owning STL values nested inside other owning
STL values are rejected, except scalar-or-`std::string` values in `std::map`.

## Common methods

| Family | Preserved C++-style methods | Added convenience methods |
| --- | --- | --- |
| Sequences | `size`, `empty`, `push_back`, `pop_back`, `insert`, `erase`, `clear`, `front`, `back` where applicable | `push`, `pop`, `add`, `remove`, `contains`, `len`, `is_empty`, `is_full`, `first`, `last`, `find`, `peek`, `set`, `get` |
| Strings | `size`, `empty`, `append`, `push_back`, `pop_back`, `find`, `compare`, `clear` | `push`, `pop`, `contains`, `len`, `is_empty`, `is_full`, `first`, `last`, `peek`, `set`, `get` |
| Ordered sets | `size`, `empty`, `insert`, `erase`, `clear` | `push`, `pop`, `add`, `remove`, `contains`, `len`, `is_empty`, `is_full`, `first`, `last`, `find`, `peek` |
| Maps | `size`, `empty`, `clear` | `set`, `add`, `get`, `find`, `contains`, `remove`, `pop`, `peek`, `first`, `last`, `keys`, `values`, `len`, `is_empty`, `is_full` |
| Adaptors | `size`, `empty`, `push`, `pop`, `top`, `front`, `back`, `clear` as applicable | `add`, `peek`, `len`, `is_empty`, `is_full`, `first`, `last`, `contains`, `find` |
| Views | `size`, `empty` | `get`, `set` (span), `first`, `last`, `front`, `back`, `peek`, `find`, `contains`, `len`, `is_empty`, `is_full`; string views also `c_str` |

Methods that do not fit a container are omitted rather than invented. For
example, forward lists are front-oriented and do not expose `push_back` or
`pop_back`. Set `pop()` removes the first/smallest element. Missing map `get()`
is a checked fatal error; `find(key, &out)` is the nonfatal lookup.

## Old C++ and new C+ examples

### 1. Vector

OLD C++:

```cpp
#include <vector>
std::vector<int> v;
v.push_back(10);
int x = v.at(0);
```

NEW C+:

```cpp
std::vector<int, arena> v;
v.push_back(10);
v.push(20);
int x = v.get(0);
```

### 2. String

OLD C++:

```cpp
#include <string>
std::string s = "ab";
s.append("cd");
s.push_back('!');
```

NEW C+:

```cpp
std::string<arena> s = "ab";
s.append("cd");
s.push('!');
int same = s.compare("abcd!") == 0;
int found = s.contains("cd");
```

### 3. Array

OLD C++:

```cpp
#include <array>
std::array<int, 4> a = {1, 2, 3, 4};
a.fill(0);
```

NEW C+:

```cpp
std::array<int, 4, arena> a;
a.fill(7);
a.set(2, 9);
int full = a.is_full();
```

### 4. Deque

OLD C++:

```cpp
#include <deque>
std::deque<int> d;
d.push_back(2);
d.push_front(1);
```

NEW C+:

```cpp
std::deque<int, data_stack> d;
d.push_back(2);
d.push_front(1);
d.insert(1, 3);
```

### 5. List

OLD C++:

```cpp
#include <list>
std::list<int> l;
l.push_back(3);
l.push_front(2);
l.remove(3);
```

NEW C+:

```cpp
std::list<int, scope> l;
l.push_back(3);
l.push_front(2);
int removed = l.remove(3);
```

### 6. ForwardList

OLD C++:

```cpp
#include <forward_list>
std::forward_list<int> f;
f.push_front(4);
f.remove(4);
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
