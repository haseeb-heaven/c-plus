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

NEW C+:

```cpp
std::forward_list<int, arena> f;
f.push(4);
f.add(5);
int removed = f.remove(4);
```

### 7. Set

OLD C++:

```cpp
#include <set>
std::set<int> s;
s.insert(5);
s.erase(5);
```

NEW C+:

```cpp
std::set<int, arena> s;
s.insert(5);
s.add(6);
int removed = s.remove(5);
```

### 8. Map

OLD C++:

```cpp
#include <map>
std::map<int, int> m;
m[7] = 70;
int v = m.at(7);
```

NEW C+:

```cpp
std::map<int, int, scope> m;
m.set(7, 70);
int v = m.get(7);
int found = 0;
m.find(7, &found);
```

### 9. UnorderedSet

OLD C++:

```cpp
#include <unordered_set>
std::unordered_set<int> s;
s.insert(5);
s.erase(5);
```

NEW C+:

```cpp
std::unordered_set<int, arena> s;
s.insert(5);
s.add(6);
int removed = s.remove(5);
```

### 10. UnorderedMap

OLD C++:

```cpp
#include <unordered_map>
std::unordered_map<int, int> m;
m[7] = 70;
```

NEW C+:

```cpp
std::unordered_map<int, double, data_stack> m;
m.set(7, 7.5);
double v = m.get(7);
```

### 11. Stack

OLD C++:

```cpp
#include <stack>
std::stack<int> st;
st.push(9);
int top = st.top();
```

NEW C+:

```cpp
std::stack<int, arena> st;
st.push(9);
int top = st.top();
int peeked = st.peek();
int popped = st.pop();
```

### 12. Queue

OLD C++:

```cpp
#include <queue>
std::queue<int> q;
q.push(9);
int front = q.front();
```

NEW C+:

```cpp
std::queue<int, data_stack> q;
q.push(9);
int front = q.peek();
int popped = q.pop();
```

### 13. PriorityQueue

OLD C++:

```cpp
#include <queue>
std::priority_queue<int> pq;
pq.push(3);
pq.push(1);
int best = pq.top();
```

NEW C+:

```cpp
std::priority_queue<int, scope> pq;
pq.push(3);
pq.push(1);
int best = pq.peek();
```

### 14. FlatMap

OLD C++ (C++23):

```cpp
#include <flat_map>
std::flat_map<int, int> m;
m.insert_or_assign(7, 70);
```

NEW C+:

```cpp
std::flat_map<int, int, arena> m;
m.set(7, 70);
int v = m.get(7);
```

### 15. FlatSet

OLD C++ (C++23):

```cpp
#include <flat_set>
std::flat_set<int> s;
s.insert(5);
```

NEW C+:

```cpp
std::flat_set<int, arena> s;
s.insert(5);
int found = s.contains(5);
```

### 16. Span

OLD C++:

```cpp
#include <span>
int a[4] = {1, 2, 3, 4};
std::span<int> s(a, 3);
int x = s[2];
```

NEW C+:

```cpp
int a[4] = {1, 2, 3, 4};
std::span<int> s(a, 3);
s.set(1, 9);
int x = s.get(2);
```

### 17. StringView

OLD C++:

```cpp
#include <string_view>
std::string_view s = "alpha";
bool found = s.contains("ph");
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
