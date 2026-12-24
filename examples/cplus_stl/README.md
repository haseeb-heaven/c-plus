# C+ STL examples

Simple, readable C+ containers. No `std::`, no heap, no complex C++ names.

```cp
#include "stdlib/ctl/vector.hp"
#include "stdlib/ctl/map.hp"

vector<double> numbers;        // default memory
numbers.push(1.5);
numbers.push(2.5);
println(numbers.length(), numbers.at(0));

string name = "Haseeb";
name.append(" Heaven");

map<int, int> users;
users.insert({1, 42});
int first = users.at(1);
```

## Run the examples

```sh
sh tests/cplus_stl/run_all.sh    # all ten example gates (CPLUS_STL_ALL ...)
```

The sequence and adaptor examples link small `--legacy-c` C ABI shim objects
(`seq_ctl_shim.cp`, `adaptor_shim.cp`, `adaptor_shim_ops.cp`) built by the
gates; the remaining examples build directly in `--default` mode.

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
- `length()` / `size()` — element count
- `is_empty()` / `empty()` — empty check
- `get(index)` / `at(index)` — read element
- `set(index, value)` — write element
- `has(value)` / `contains(value)` — membership
- `find(value)` — index or -1
- `clear()` — remove all elements
- `first()` / `front()`, `last()` / `back()` — ends

Container-specific:

- `map.insert({key, value})`, `map.at(key)`, `map.contains(key)`, `map.erase(key)`
- `set.insert(value)` / `set.add(value)`, `set.remove(value)`
- `queue.enqueue(value)`, `queue.dequeue()`
- `stack.push(value)`, `stack.pop()`, `stack.top()`
- `string.append(text)`, `string.c_str()`

`span<T>` and `string_view<char>` are borrowed views: no policy, no allocation.

## Layout

Simple unified container names — policy and variant are optional:

- `array<T, N>` — fixed size, default stack memory
- `vector<T>` / `vector<T, mem>` — growable sequence
- `list<T>` / `list<T, mem, type::forward|type::doubly>` — linked list (`doubly` default, `type::forward` singly-linked)
- `map<K, V>` / `map<K, V, mem, type::ordered|type::unordered|type::flat>` — key-value map (`ordered` default)
- `set<T>` / `set<T, mem, type::ordered|type::unordered|type::flat>` — set (`ordered` default)
- `queue<T>` / `queue<T, mem, type::fifo|type::priority>` — FIFO or priority queue
- `deque<T>`, `stack<T>`, `string<mem>`

Legacy C++ spellings (`std::...`) stay supported inside the compiler for C++ compatibility.
