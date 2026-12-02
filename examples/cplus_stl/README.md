# C+ STL examples

Simple, readable C+ containers. No `std::`, no heap, no complex C++ names.

```cp
#include "cplus/cplus.h"
#include "stdlib/cplus_stl/template_runtime.hp"

vector<double> numbers;        // default memory
numbers.push(1.5);
numbers.push(2.5);
println(numbers.len(), numbers.at(0));

string name = "Haseeb";
name.append(" Heaven");

map<int, int> users;
users.set(1, 42);
int first = users.get(1);
```

## Memory

The memory policy is optional. Default is `data_stack`.

```cp
vector<int> a;            // default: data_stack
vector<int, arena> b;     // arena
vector<int, stack> c;     // stack (LIFO)
vector<int, pool> d;      // pool (fixed-slot reuse)
vector<int, scope> e;     // scope (rewound at scope exit)
```

Policies are independent. Owning objects track their allocations so drops are safe in LIFO order. No `malloc`, `free`, GC, or hidden heap fallback.

## Methods

Simple names everywhere:

- `push(value)` / `add(value)` — add an element
- `pop()` — remove and return last/top element
- `len()` / `size()` / `length()` — element count
- `is_empty()` / `empty()` — empty check
- `get(index)` / `at(index)` — read element
- `set(index, value)` — write element
- `has(value)` / `contains(value)` — membership
- `find(value)` — index or -1
- `clear()` — remove all elements
- `first()` / `front()`, `last()` / `back()` — ends

Container-specific:

- `map.set(key, value)`, `map.get(key)`, `map.has(key)`, `map.remove(key)`
- `set.insert(value)` / `set.add(value)`, `set.remove(value)`
- `queue.enqueue(value)`, `queue.dequeue()`
- `stack.push(value)`, `stack.pop()`, `stack.top()`
- `string.append(text)`, `string.c_str()`

`span<T>` and `string_view<char>` are borrowed views: no policy, no allocation.

## Layout

Simple unified container names — policy and variant are optional:

- `array<T, N>` — fixed size, default stack memory
- `vector<T>` / `vector<T, mem>` — growable sequence
- `list<T>` / `list<T, mem, forward|doubly>` — linked list (`doubly` default, `forward` singly-linked)
- `map<K, V>` / `map<K, V, mem, ordered|unordered|flat>` — key-value map (`ordered` default)
- `set<T>` / `set<T, mem, ordered|unordered|flat>` — set (`ordered` default)
- `queue<T>` / `queue<T, mem, fifo|priority>` — FIFO or priority queue
- `deque<T>`, `stack<T>`, `string<mem>`

Legacy C++ spellings (`std::...`) stay supported inside the compiler for C++ compatibility.
