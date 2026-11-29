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

NEW C+:

```cpp
std::string_view<char> s = "alpha";
int found = s.contains("ph");
```

### 18. Multiset

OLD C++:

```cpp
#include <set>
std::multiset<int> s;
s.insert(3);
s.insert(3);
```

NEW C+:

```cpp
std::multiset<int, arena> s;
s.insert(3);
s.add(3);
size_t count = s.len();
```

### 19. FlatMultiSet

OLD C++ (C++23):

```cpp
#include <flat_set>
std::flat_multiset<int> s;
s.insert(3);
s.insert(3);
```

NEW C+:

```cpp
std::flat_multiset<int, scope> s;
s.insert(3);
s.add(3);
int removed = s.remove(3);
```

### 20. FlatMultiMap

OLD C++ (C++23):

```cpp
#include <flat_map>
std::flat_multimap<int, int> m;
m.insert({7, 70});
m.insert({7, 71});
```

NEW C+:

```cpp
std::flat_multimap<int, int, arena> m;
m.set(7, 70);
m.add(7, 71);
```

### 21. InplaceVector

OLD C++ (C++26):

```cpp
#include <inplace_vector>
std::inplace_vector<int, 2> v;
v.push_back(9);
```

NEW C+:

```cpp
std::inplace_vector<int, 2, stack> v;
v.push(9);
int refused = v.push(10);
```

### 22. BitVector

OLD C++:

```cpp
#include <vector>
std::vector<bool> bits;
bits.push_back(true);
```

NEW C+:

```cpp
std::bit_vector<stack> bits;
bits.push(true);
bits.set(0, false);
int refused = bits.insert(0, true);
```

`insert` returns `-1` when checked capacity growth is exhausted.

### 23. BTreeSet

OLD C++ (non-ISO conceptual name):

```cpp
btree_set<int> s;
s.insert(3);
```

NEW C+:

```cpp
std::btree_set<int, arena> s;
s.insert(3);
int found = s.contains(3);
```

### 24. Hive

OLD C++ (C++26):

```cpp
#include <hive>
std::hive<int> h;
h.insert(4);
```

NEW C+:

```cpp
std::hive<int, data_stack> h;
h.push(4);
h.add(5);
int found = h.contains(4);
```

### 25. SwissMap

OLD C++ (non-ISO conceptual name):

```cpp
swiss_map<int, int> m;
m.insert_or_assign(7, 70);
```

NEW C+:

```cpp
std::swiss_map<int, int, scope> m;
m.set(7, 70);
int v = m.get(7);
```

### 26. HashMap

OLD C++ (non-ISO conceptual name):

```cpp
hash_map<int, int> m;
m[7] = 70;
```

NEW C+:

```cpp
std::hash_map<int, int, arena> m;
m.set(7, 70);
int v = m.get(7);
```

## Memory and lifetime contract

- All owning templates use VM-reserved data-stack storage. There is no heap
  allocator, heap fallback, or garbage collector in this layer.
- Typed vectors grow by chained segments and preserve existing element
  addresses. Strings use a private VM-backed data stack and top-block growth.
  Lists, forward lists, ordered/hash tree nodes, deques, and hives preserve
  element addresses across growth.
- C+ flat set/map, multiset/multimap, SwissMap, HashMap, and BitVector use
  stable node-backed CTL storage while retaining their C+ source names and
  methods; live element addresses do not move during growth.
- Generic CTL allocation exhaustion terminates with `CPLUS_EXIT_RESOURCE` so a
  void-returning CTL operation cannot silently report success or dereference a
  null allocation. Typed vector/string/bit-vector capacity refusal is checked.
- `drop()` is explicit and idempotent for generated wrappers. Same-policy
  objects have independent ownership-mark stacks; out-of-order drops fail
  closed rather than reclaiming another live object.
- `Span` and `StringView` store only a pointer and length. Their backing owner
  must outlive the view; dropping a view does not free its backing storage.

## Verification

The canonical executable gate is `tests/cplus_stl/run_templates.sh`. The
aggregate `tests/cplus_stl/run_all.sh` also runs policy, sequence, associative,
view, adaptor, old/new, C++, ABI, and no-heap gates. Results are host-specific;
see [STL_EXTENSION_STATUS.md](STL_EXTENSION_STATUS.md) for the latest recorded
run and [STL_EXTENSION_MEMORY.md](STL_EXTENSION_MEMORY.md) for storage details.
