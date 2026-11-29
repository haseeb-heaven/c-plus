<!-- C+ STL extension specification. The body through section 5 is the authoritative user-supplied text, reproduced verbatim as data. The HONEST STATUS section at the end is added by the documenting agent and is explicitly not part of the user-supplied spec. -->

# C+ STL extension specification

> **Provenance.** The text below from the opening paragraph through the end of
> section 5 is the authoritative specification supplied by the user. It is
> reproduced verbatim: every heading, statement, requirement and wording is
> preserved. Only Markdown presentation (a document title, code fences around
> standalone code lines, and paragraph breaks) has been added. The
> **HONEST STATUS** section at the end is not part of the user-supplied spec;
> it records the current compiler and gate reality.

Got it. I understand the distinction now.

C+ must keep C++ syntax. Absolutely no Goose syntax. Only the memory architecture comes from Goose. The new features should look like extensions of C++ STL, not a different programming language.

The rule is:

- Preserve existing C++ syntax and existing C+ methods.
- Add new memory policies such as `arena`.
- Add convenient methods such as `push()` alongside `push_back()`.
- Never require users to rewrite existing C++ code.
- Use Goose-style compiler-managed data stacks internally, with no heap.

# 1. New C+ container syntax

The following are proposed APIs. Existing C++ examples remain valid C++.

## Vector

Previously existing C++ syntax — preserve:

```cpp
std::vector<int> numbers; numbers.push_back(10); numbers.pop_back(); numbers.size(); numbers.clear(); numbers.empty();
```

New C+ syntax — add:

```cpp
std::vector<int, arena> numbers; numbers.push(10); numbers.push(20); numbers.pop(); numbers.len(); numbers.is_empty(); numbers.is_full(); numbers.first(); numbers.last(); numbers.contains(10); numbers.remove(10); numbers.find(20);
```

Additional memory options: std::vector<int, stack>; std::vector<int, arena>; std::vector<int, data_stack>. All three use compiler-managed data-stack storage, not heap allocation.

## String

Preserve:

```cpp
std::string name = "Haseeb"; name.append(" Heaven"); name.push_back('!'); name.size(); name.clear();
```

Add:

```cpp
std::string<arena> name = "Haseeb"; name.append(" Heaven"); name.push('!'); name.trim(); name.replace("Heaven", "Developer"); name.len(); name.contains("Dev"); name.starts_with("Haseeb"); name.ends_with("Developer"); name.remove(0, 2);
```

## Array

Preserve:

```cpp
std::array<int, 5> numbers = {1, 2, 3, 4, 5}; numbers.size(); numbers.front(); numbers.back(); numbers.fill(0);
```

New methods:

```cpp
numbers.len(); numbers.first(); numbers.last(); numbers.contains(3); numbers.is_empty(); numbers.clear();
```

## Deque

Preserve:

```cpp
std::deque<int> values; values.push_back(10); values.push_front(20); values.pop_back(); values.pop_front();
```

Add:

```cpp
std::deque<int, arena> values; values.push(10); values.push_front(20); values.push_back(30); values.pop(); values.remove_front(); values.remove_back(); values.first(); values.last(); values.len(); values.is_empty();
```

## List

Preserve:

```cpp
std::list<int> values; values.push_back(10); values.push_front(20); values.remove(10); values.size();
```

Add:

```cpp
std::list<int, arena> values; values.push(10); values.add(20); values.remove(10); values.contains(20); values.first(); values.last(); values.len(); values.clear();
```

## Forward List

Preserve:

```cpp
std::forward_list<int> values; values.push_front(10); values.remove(10);
```

Add:

```cpp
std::forward_list<int, arena> values; values.push(10); values.add(20); values.remove(10); values.contains(20); values.first(); values.clear();
```

## Set

Preserve:

```cpp
std::set<int> numbers; numbers.insert(10); numbers.contains(10); numbers.erase(10); numbers.size();
```

Add:

```cpp
std::set<int, arena> numbers; numbers.add(10); numbers.insert(20); numbers.contains(10); numbers.remove(20); numbers.min(); numbers.max(); numbers.len(); numbers.is_empty();
```

## Map

Preserve:

```cpp
std::map<int, std::string> users; users[1] = "Haseeb"; users.insert({2, "Ali"}); users.find(1); users.erase(2);
```

Add:

```cpp
std::map<int, std::string, arena> users; users.set(1, "Haseeb"); users.set(2, "Ali"); users.get(1); users.contains(2); users.remove(2); users.keys(); users.values(); users.len(); users.is_empty();
```

## Unordered Set

Preserve:

```cpp
std::unordered_set<int> ids; ids.insert(10); ids.contains(10); ids.erase(10);
```

Add:

```cpp
std::unordered_set<int, arena> ids; ids.add(10); ids.contains(10); ids.remove(10); ids.len(); ids.is_empty();
```

## Unordered Map

Preserve:

```cpp
std::unordered_map<int, int> scores; scores[1] = 100; scores.find(1); scores.erase(1);
```

Add:

```cpp
std::unordered_map<int, int, arena> scores; scores.set(1, 100); scores.get(1); scores.contains(1); scores.remove(1); scores.len(); scores.clear();
```

## Stack

Preserve:

```cpp
std::stack<int> values; values.push(10); values.top(); values.pop();
```

New methods:

```cpp
std::stack<int, arena> values; values.push(10); values.peek(); values.pop(); values.len(); values.is_empty(); values.is_full();
```

## Queue

Preserve:

```cpp
std::queue<int> tasks; tasks.push(10); tasks.front(); tasks.back(); tasks.pop();
```

New methods:

```cpp
std::queue<int, arena> tasks; tasks.enqueue(10); tasks.dequeue(); tasks.peek(); tasks.len(); tasks.is_empty();
```

## Priority Queue

Preserve:

```cpp
std::priority_queue<int> jobs; jobs.push(10); jobs.top(); jobs.pop();
```

New methods:

```cpp
std::priority_queue<int, arena> jobs; jobs.push(10); jobs.peek(); jobs.pop(); jobs.max(); jobs.len(); jobs.is_empty();
```

## Flat Map and Flat Set

Preserve:

```cpp
std::flat_map<int, int> prices; std::flat_set<int> ids; prices.insert({1, 100}); ids.insert(10);
```

Add:

```cpp
std::flat_map<int, int, arena> prices; std::flat_set<int, arena> ids; prices.set(1, 100); prices.get(1); prices.remove(1); ids.add(10); ids.contains(10); ids.remove(10);
```

## Span and String View

Preserve:

```cpp
std::span<int> values(data); std::string_view text = "Hello"; values.size(); text.size();
```

New methods:

```cpp
values.len(); values.first(); values.last(); values.is_empty(); text.len(); text.contains("ell"); text.starts_with("Hel"); text.ends_with("lo");
```

These are borrowed views, not owning containers, so they do not need arena allocation.

# 2. New C+ memory syntax

Keep the C++ template style: std::vector<int, arena> numbers; std::string<arena> name; std::map<int, int, arena> values;

Policies: stack = compiler-managed stack storage; arena = compiler-managed growable data-stack region; data_stack = explicit data-stack storage; scope = storage reclaimed at scope exit. All policies must be heap-free.

Example:

```cpp
void process() { std::vector<int, arena> numbers; numbers.push(10); numbers.push(20); numbers.push(30); std::string<arena> name = "Haseeb"; name.append(" Heaven"); }
```

— no heap allocations; compiler assigns and manages the necessary data stacks.

# 3. New methods across all containers

push (easier insertion), pop (easier removal), add (convenient insertion), remove (convenient deletion), contains (membership), len (shorter size query), is_empty, is_full, first, last, find, clear, peek, set (map assignment), get (map lookup). Do not remove push_back(), pop_back(), size(), empty(), insert(), erase() or any existing APIs.

# 4. Critical compatibility requirement

Two goals: (1) C++ compatibility: existing C++ programs, standard-library syntax and C++ libraries continue to work unchanged. (2) C+ extensions: new memory-policy template arguments and convenience methods are additive features implemented by C+. Standard C++ std::vector does not accept arena as second template argument; C+ must provide its own compatible extension or namespace implementation rather than silently changing the real C++ standard library. Goose-style data stacks must handle nested values, growth, references and destruction without moving live elements or falling back to heap allocation.

# 5. Final instruction for implementation

C+ STL Extension: Preserve C++ Syntax and Add New APIs. Use CTL as the container foundation and Goose only as the internal memory-management reference. IMPORTANT: Do not use Goose language syntax. Do not introduce a new language syntax. C+ must retain familiar C++ template and method-call syntax.

Preserve everything: all existing C+ source, existing C++ compatibility, original C compatibility, C ABI and exported symbols, existing methods such as push_back(), pop_back(), size(), empty(), insert(), erase(). Never replace or break existing APIs.

Add new C++-style memory policies: std::vector<int, arena>, std::vector<int, stack>, std::string<arena>, std::map<int, int, arena>, std::unordered_map<int, int, arena> — new C+ extensions, not modifications to standard C++ library templates.

Add convenience methods: push(), pop(), add(), remove(), contains(), len(), is_empty(), is_full(), first(), last(), find(), peek(), set(), get(). Keep old methods alongside new methods.

Apply the extensions to every CTL container: Vector, Array, Deque, List, ForwardList, String, BitVector, Set, Map, UnorderedSet, UnorderedMap, Stack, Queue, PriorityQueue, BTreeSet, FlatSet, FlatMultiSet, FlatMap, FlatMultiMap, InplaceVector, Hive, Span, StringView, SwissMap, HashMap. Show the old C++ syntax and new C+ syntax for each.

Memory implementation: Use Goose-style compiler-managed data stacks internally; absolutely no heap; no malloc, calloc, realloc or free; no hidden heap fallback; no garbage collector; no general-purpose heap allocator; use compiler-assigned data-stack regions; support growing containers without moving existing live elements; use scope-based reclamation; preserve correct object destruction and reference lifetimes.

Final goal: C+ should look and feel like C++, preserve existing C++ and C compatibility, introduce better STL methods and memory policies, internally use Goose-style heap-free data-stack memory management. Do not introduce Goose syntax. Only adopt its memory architecture. The central design is: C++ syntax stays; existing APIs stay; new APIs and memory-policy template arguments are added; only the underlying memory implementation changes for new C+ containers.

## HONEST STATUS (not part of the user-supplied specification)

This section was added by the documenting agent. It is not part of the
authoritative spec text above. It records what the current C+ compiler and the
current gate snapshots actually do. Nothing here should be read as a claim that
the `std::` syntax in sections 1–5 compiles in C+ today.

### Current compiler limitations

- There is no `std::` namespace in C+. The C+ frontend has no C++ namespace or
  `::` support, and the C++ standard headers (`<vector>`, `<map>`, `<string>`,
  …) are neither supplied nor shadowed.
- Angle-bracket template syntax is not accepted: `vector<int>`,
  `std::vector<int, arena>` and `std::string<arena>` are reference spellings
  only. The driver lowers C+ text to C and has no template frontend.
- There is no `let` binding form and no `&str` reference-string type in C+.
  Those spellings come from Goose-language examples, not from C+ source.
- Method-call sugar is resolved from spelled concrete declarations; there is no
  type inference or overload resolution.
- The supported equivalents are macro arguments and concrete C+ classes /
  functions, for example `set(int, arena)` and `array(3, CPLUS_STL_STACK)`,
  plus the `Stl*` macro-family helpers (`StlVec(int, arena)`, `StlInit`,
  `Stl_push`, `Stl_len`, `Stl_drop`). Memory policies (`arena`, `stack`,
  `data_stack`, `scope`) are macro arguments, not language template parameters.

### Current gate results (snapshot evidence, host-specific)

| Gate | Command | Result |
| --- | --- | --- |
| Aggregate STL gate | `sh tests/cplus_stl/run_all.sh` | `CPLUS_STL_ALL 201 201 0` |
| User-facing no-heap audit | `sh tests/cplus_stl/run_no_heap_audit.sh` | `CPLUS_STL_NOHEAP_AUDIT 23 0 PASS` |
| Shared-primitive no-heap root audit | `sh tests/cplus_stl/run_no_heap_root.sh` | `NO_HEAP_ROOT 2 0 PASS` |
| Core tests | `./tests/run_tests.sh` | `196 passed, 0 failed` (196/0) |

A passing gate is evidence for this host, inputs and toolchain, not a proof of
memory safety. The `23 0 PASS` audit reports zero allocator *call* sites in the
user-facing C+ STL headers after stripping comments, strings and identifiers;
the `2 0 PASS` root audit covers `stdlib/datastack.hp` and `stdlib/arena.hp`.

### NOT_SUPPORTED (today)

- Literal `std::vector<int, arena>`, `std::vector<int, stack>`,
  `std::string<arena>`, `std::map<int, int, arena>`,
  `std::unordered_map<int, int, arena>` or any other `std::…` spelling in
  compilable C+ source.
- `namespace`, `::`, angle-bracket templates, `let` bindings, `&str`, and any
  Goose-language syntax in C+ source. Only the Goose-style memory architecture
  (compiler-managed data stacks, scoped arenas, one-store release) is adopted.
- Modifying, vendoring or shadowing the real ISO C++ standard library so that
  it accepts `arena` as a template argument. Existing C++ headers and the C ABI
  are untouched.
- Heap allocation or heap fallback anywhere in the new extension: no `malloc`,
  `calloc`, `realloc`, `free`, `new`, `delete`, `cplus_alloc` / `cplus_release`,
  checked-heap allocator calls, or garbage collector.
- ABI identity between the new C+ containers and `std::vector`, `std::map` or
  `std::string`: these are new library types with out-of-band metadata and
  different ownership/layout, not links to ISO C++ containers.
- Moving live elements during growth for `arena`, `data_stack` and `scope`
  policies; `stack` is fixed-capacity and refuses growth (`is_full` is
  authoritative).
- Claims that the whole process is heap-free: legacy C, precompiled C
  libraries, C ABI shims and vendored C keep their allocators. "No heap" is an
  opt-in policy for the new C+ layer only.
- Claims of production readiness, general memory safety, or live-game success
  based on a build, an emulator or a green gate alone.
