# C+ STL examples: C++ surface with heap-free policies

The executable examples use literal C+ templates. They keep C++-looking type
and method syntax while adding an explicit storage policy. Ordinary `.cpp`
files still use the real C++ standard library; these `std::` spellings are a
C+ source extension, not a replacement for ISO C++ headers or container ABI.

```cpp
#include "cplus/cplus.h"
#include "stdlib/cplus_stl/template_runtime.hp"

std::vector<double, arena> numbers;
numbers.push_back(1.5);
numbers.add(2.5);

std::string<data_stack> name = "Haseeb";
name.append(" Heaven");

std::map<int, std::string<scope>, scope> users;
users.set(1, "Haseeb");
const char *first_user = users.get(1);
```

## Policies and ownership

- `arena`: bump allocation from compiler-managed DataStack regions.
- `stack`: strictly LIFO DataStack release.
- `data_stack`: the default policy for owning templates.
- `scope`: scope-reclaimed DataStack storage.

Policies have independent cursors. Owning objects register allocation-phase
marks so interleaved objects can be dropped safely in LIFO order without
reclaiming a newer object's storage. Scope exit performs final reclamation.
There is no `malloc`, `calloc`, `realloc`, `free`, hidden heap fallback, garbage
collector, or general-purpose heap allocator.

`std::span<T>` and `std::string_view<char>` are borrowed views. They take no
policy and allocate nothing. The source bytes must outlive the view.

## Methods

Existing C++ names remain available where they apply: `push_back`, `pop_back`,
`size`, `empty`, `insert`, `erase`, `at`, `front`, `back`, `push`, `pop`, `top`,
`append`, `find`, and `clear`. Additive C+ conveniences include `push`, `add`,
`remove`, `contains`, `len`, `is_empty`, `is_full`, `first`, `last`, `find`,
`peek`, `set`, and `get`.

Map `get(key)` is a checked fatal lookup when the key is absent. Use
`find(key, &out)` for a nonfatal lookup. Sequence and view `get(index)` return
the element at that index. Set `pop()` removes the first/smallest element.
`forward_list` remains front-oriented and does not invent back operations.

## Stable growth

Segmented typed vectors and strings, node-based containers, deques, and hives
preserve live element addresses during growth. C+ `flat_set`, `flat_map`,
`multiset`, `flat_multiset`, `SwissMap`, `HashMap`, and `BitVector` retain their
C+ source names and methods while using stable node-backed CTL storage.
Fixed-size arrays and bounded in-place vectors do not grow beyond their declared
capacity. Borrowed views do not own storage.

## Old / new example index

Each file keeps its ordinary C++ reference beside the executable C+ form.

| Example | OLD C++ | NEW C+ |
| --- | --- | --- |
| `vector.cp` | `std::vector<double>` | `std::vector<double, arena>` |
| `string.cp` | `std::string` | `std::string<arena>` |
| `array.cp` | `std::array<int, 3>` | `std::array<int, 3, stack>` |
| `deque.cp` | `std::deque<int>` | `std::deque<int, arena>` |
| `list.cp` | `std::list<int>` | `std::list<int, scope>` |
| `forward_list.cp` | `std::forward_list<int>` | `std::forward_list<int, data_stack>` |
| `set.cp` | `std::set<int>` | `std::set<int, scope>` |
| `map.cp` | `std::map<int, int>` | `std::map<int, int, scope>` |
| `unordered_set.cp` | `std::unordered_set<int>` | `std::unordered_set<int, arena>` |
| `unordered_map.cp` | `std::unordered_map<const char *, int>` | `std::unordered_map<const char *, int, arena>` |
| `stack.cp` | `std::stack<int>` | `std::stack<int, data_stack>` |
| `queue.cp` | `std::queue<int>` | `std::queue<int, data_stack>` |
| `priority_queue.cp` | `std::priority_queue<int>` | `std::priority_queue<int, arena>` |
| `span_string_view.cp` | `std::span` / `std::string_view` | borrowed literal templates, no policy |
| `flat_map_flat_set.cp` | `std::flat_map` / `std::flat_set` | `std::flat_map<int, int, arena>` / `std::flat_set<int, arena>` |

The remaining families are exercised by the literal-template examples under
`tests/cplus_stl/examples`: `inplace_vector`, `bit_vector`, `hive`, `multiset`,
`flat_multiset`, `flat_multimap`, `btree_set`, `swiss_map`, and `hash_map`.

The `seq_*`, `assoc_*`, and `adaptor_*` examples remain executable legacy-API
compatibility coverage. They are not the primary syntax for new C+ code.

## Build and verify

From the repository root, with `build-alpha/c+` already built:

```sh
sh tests/cplus_stl/run_oldnew.sh     # CPLUS_STL_OLDNEW 15 15 0
sh tests/cplus_stl/run_templates.sh  # CPLUS_STL_TEMPLATES 12 12 0
sh tests/cplus_stl/run_seq.sh        # legacy sequence API
sh tests/cplus_stl/run_assoc.sh      # legacy associative API
sh tests/cplus_stl/run_adaptors.sh   # legacy adaptor API
sh tests/cplus_stl/run_all.sh        # all STL gates
```

The old/new gate compiles each example directly without legacy shim objects,
runs it twice, requires deterministic byte-exact stdout and empty stderr, and
rejects binaries that reference `malloc`, `calloc`, `realloc`, or `free`.
Set `CPLUS_BIN` or `CPLUS_BUILD_ROOT` to override the compiler. The aggregate
also covers policies, views, real C++ compatibility, C ABI compatibility, and
no-heap audits; it makes no production, live-game, or thread-safety claim.
