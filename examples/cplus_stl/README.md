# C+ STL examples: old C++ vs new C+

Every example in this directory is a side-by-side migration note. The rule is
**preserve the C++ surface exactly and add only a memory-policy argument**.
The old column is ordinary C++ and is never rewritten; the new column changes
the container's storage to a stack/DataStack policy and nothing else. C++
method names (push_back, pop_back, size, empty, insert, erase, at, front,
back, push, top, pop, append, find, clear) are kept. Convenience aliases
(len, is_empty, first, last, push, add) are additive and never replace a C++
name.

## What this compiler can and cannot spell

C+ is C17 plus resource struct, class, managed and owned. It lowers to C
before the C preprocessor runs. It has **no namespaces, no templates, no
`std::` and no C++ standard headers**. Verified probes with build-alpha/c+:

| Spelling | Result |
| --- | --- |
| `#include <vector>` + `std::vector<int, arena> v;` | REJECT: no C++ std headers |
| `namespace cplus { }` + `cplus::vector<int> v;` | REJECT: no namespaces / `::` |
| `vector<int> v = vector<int>();` | REJECT: no angle-bracket templates |
| `#define StlVec(T, P) stl_vec_##T##_##P`; `StlVec(int, arena) v;` | ACCEPT: macro alias |
| `StlVec(int, arena) v; v.push_back(1);` | LIMIT: method sugar needs a spelled class declaration |
| `StlVec(int, arena) v = StlVec(int, arena)();` | LIMIT: macro aliases have no constructor sugar |

So the literal `std::array<int, 3, arena>` spelling does **not** compile
here; it is shown only as the C++ reference. The supported C+ equivalents are
the three forms below. All are C++-shaped, and all carry an explicit policy.

There is no `StlArray(int, 3, arena)` macro in this checkout: adding one that
produces a type alias would also break `readings.at(...)` method sugar, because
C+ lowers method calls before the C preprocessor expands macros. The supported
spellings are the concrete-class constructor form for sequences and the
`set(T, P)` / `map(T, U, P)` alias families for associative containers.

### 1. Associative macro aliases (stdlib/stl/*.hp) - the primary form

These headers publish a macro alias whose type arguments include the policy -
the exact analogue of `std::map<int, int, arena>`:

    #include "stdlib/stl/map.hp"
    map(int, int, arena) scores;          /* macro -> plain-C typedef */
    map_init(int, int, arena, scores);
    map_insert(int, int, arena, scores, 1, 100);
    int value = -1;
    map_get(int, int, arena, scores, 1, &value);
    map_erase(int, int, arena, scores, 1);

Aliases: set(T,P), multiset(T,P), map(T,U,P), unordered_set(T,P),
unordered_map(T,U,P), flat_set(T,P), flat_map(T,U,P), flat_multiset(T,P),
flat_multimap(T,U,P), btree_set(T,P), hash_map(T,U,P), swiss_map(T,U,P).
Each has *_init, *_drop and C++ method helpers: *_insert, *_erase, *_get,
*_set, *_contains, *_size, *_empty, *_clear. Additive aliases: *_len,
*_is_empty, *_find, *_keys, *_values. Storage is heap-free DataStack/arena,
reclaimed by *_drop or a scope rewind.

Because a macro alias is not visible to C+ lowering, method-call sugar
(scores.size()) and constructor sugar (map(...)) are unavailable on the
alias; use the helper macros above. Where a concrete class name is spelled
directly, ordinary C+ method sugar keeps working.

### 2. String constructor macro (stdlib/string_policy.hp)

The supported equivalent of `std::string<arena> s = "ab";` is a policy
constructor macro on a plainly spelled class declaration, so method sugar
still works:

    #include "stdlib/string_policy.hp"
    string greeting = string_arena("Hello");   /* DataStack, no heap malloc */
    greeting.append(", world");
    int same = greeting.compare("Hello, world") == 0;

A macro that expands the whole declaration is deliberately not provided: it
would hide the string class binding from the C+ rewriter and break
greeting.size().

### 3. Sequence and adaptor classes: policy as a constructor argument

The fixed and growable sequence classes and the CTL adaptor classes are
spelled as ordinary C++ class constructions with the policy as an added
argument:

    #include "stdlib/cplus_stl/vector.hp"
    vector readings = vector(4, CPLUS_STL_DATA_STACK);
    readings.push_back(10);
    int middle = 0; readings.at(1, &middle);

    #include "stdlib/stl_adaptors.hp"
    stl_stack pending = stl_stack(CPLUS_STL_POLICY_DATA_STACK, 8);
    pending.push(10);
    int top = 0; pending.top(&top);

Policy tags: CPLUS_STL_ARENA, CPLUS_STL_STACK, CPLUS_STL_DATA_STACK,
CPLUS_STL_SCOPE (stdlib/cplus_stl/policy.hp) and
CPLUS_STL_POLICY_{ARENA,STACK,DATA_STACK,SCOPE} (stdlib/stl_adaptors_abi.h).
Views (ctl_span, string_view) borrow bytes, own no storage and take no policy.

## Memory model

Vendored CTL in third_party/ctl/ is the foundation and is never edited.
One-time legacy-C shims (seq_ctl_shim.cp, adaptor_shim.cp,
adaptor_shim_ops.cp) redirect CTL allocation to thread DataStack bumps with
free a no-op; reclamation is one scope rewind. No user example calls the
process heap, uses cplus_new, or introduces a keyword. No C struct layout,
sizeof or alignof is changed; policy metadata lives in the wrapper.

## Old / new example index

| Example | OLD C++ | NEW C+ (policy only) |
| --- | --- | --- |
| vector.cp | std::vector<int> v; | vector v = vector(4, DATA_STACK); |
| array.cp | std::array<int, 3> a = {10,20,30}; | array a = array(3, STACK); + push_back |
| deque.cp / list.cp / forward_list.cp | std::deque/list/forward_list<int> | deque/list/forward_list(cap, policy) |
| set.cp | std::set<int> | set(int, scope) |
| map.cp | std::map<int,int> | map(int, int, scope) |
| unordered_set.cp | std::unordered_set<int> | unordered_set(int, arena) |
| unordered_map.cp | std::unordered_map<int,int> | unordered_map(int, int, arena) |
| stack.cp / queue.cp | std::stack/queue<int> | stl_stack/stl_queue(policy, cap) |
| priority_queue.cp | std::priority_queue<int> | stl_priority_queue(arena, cap) |
| string.cp | std::string s = "Hello"; | string s = string_arena("Hello"); |
| span_string_view.cp | std::span / std::string_view | borrow-only views, no policy |

The seq_*, assoc_*, adaptor_* and string_* examples are the same story for the
remaining containers and methods.

## Build and verify

    sh tests/cplus_stl/run_oldnew.sh     # CPLUS_STL_OLDNEW 15 15 0
    sh tests/cplus_stl/run_seq.sh        # CPLUS_STL_SEQ 7 7 0
    sh tests/cplus_stl/run_assoc.sh      # CPLUS_STL_ASSOC 12 12 0
    sh tests/cplus_stl/run_adaptors.sh   # CPLUS_STL_ADAPTORS 4 4 0
    sh tests/cplus_stl/run_all.sh        # CPLUS_STL_ALL ...

Set CPLUS_BIN or CPLUS_BUILD_ROOT to override the compiler. Gates prove
header compilation, the C++ and C+ method names, DataStack-backed execution
and byte-exact stdout. They make no production, live-game or thread-safety
claim.
