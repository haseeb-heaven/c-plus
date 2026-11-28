## C+ STL sequence extension examples

Seven sequence containers preserve C++ method names and add C+ spellings:

| Header | C++ methods | C+ methods |
| --- | --- | --- |
| `stdlib/cplus_stl/vector.hp` | `push_back` `pop_back` `size` `empty` `insert` `erase` `front` `back` `clear` | `push` `pop` `add` `remove` `contains` `len` `is_empty` `is_full` `first` `last` `find` `peek` |
| `stdlib/cplus_stl/array.hp` | `size` `empty` `fill` `set` `at` | same C+ set, plus fixed-capacity `is_full` |
| `stdlib/cplus_stl/deque.hp` | as vector plus `push_front` `pop_front` | same C+ set |
| `stdlib/cplus_stl/list.hp` | as deque plus `remove` | same C+ set |
| `stdlib/cplus_stl/forward_list.hp` | `push_front` `pop_front` `size` `empty` `front` `insert` `erase` `remove` | same C+ set; `last` scans |
| `stdlib/cplus_stl/inplace_vector.hp` | as vector plus `fill` `capacity` | same C+ set, `is_full` at 16 |
| `stdlib/cplus_stl/bit_vector.hp` | `push_back` `pop_back` `size` `empty` `set` `at` `clear` | same C+ set on 0/1 bits |

Every constructor takes `(capacity, memory_policy)`.  Policy tags come from
`stdlib/cplus_stl/policy.hp`: `CPLUS_STL_ARENA`, `CPLUS_STL_STACK`,
`CPLUS_STL_DATA_STACK`, `CPLUS_STL_SCOPE`.  `SCOPE` rewinds the saved
DataStack mark in `drop()`; the other tags leave bytes to the enclosing
scope.  `STACK` selects inline storage for the fixed-capacity containers.

Vendored CTL in `third_party/ctl/` is the foundation.  C+ lowers before the C
preprocessor, so a template cannot be emitted by a macro into a C+ class; the
seven classes are declared literally with `int` elements and expose ordinary
method-call syntax.  CTL itself is consumed through a single legacy-C ABI
shim (`seq_ctl_shim.cp`): its allocator calls are DataStack bumps and its
frees are no-ops, so no heap allocator or `cplus_new` appears in user code.

Build one example from the repository root (the shim and runtime objects are
built by the gate):

    c+ examples/cplus_stl/seq_vector.cp --default --sanitize=none -I. \
        seq_runtime.o seq_shim.o -o /tmp/seq_vector

Run all seven gates with:

    sh tests/cplus_stl/run_seq.sh

The final line is `CPLUS_STL_SEQ <cases> <pass> <fail>`.  Set `CPLUS_BIN` or
`CPLUS_BUILD_ROOT` to override the compiler.
# C+ STL adaptor containers (stack, queue, priority_queue, hive)

Four header-only C+ classes in `stdlib/stl_adaptors.hp` wrap the vendored CTL
containers through the opaque-handle C ABI in `stdlib/stl_adaptors_abi.h`.
The implementation is founded on `third_party/ctl/ctl/{deque,vector,
priority_queue,hive}.h`; **no vendored header is edited**. A one-time C shim
(`adaptor_shim.cp`, `adaptor_shim_ops.cp`) is built in `--legacy-c` mode and
redirects CTL's `malloc`/`calloc`/`realloc` to the thread-local DataStack,
with `free` a no-op. Every container byte is reclaimed by a scope rewind, not
by per-object frees. No C+ example calls the process heap, uses `cplus_new`,
or introduces a language keyword or Goose syntax.

## Memory-policy tag

Each constructor takes a policy tag and a capacity hint (only the bounded
`STACK` policy uses `capacity`):

| Tag | Value | DataStack region | Reclaim |
| --- | --- | --- | --- |
| `CPLUS_STL_POLICY_DATA_STACK` | 0 | plain thread bump | enclosing scope |
| `CPLUS_STL_POLICY_SCOPE` | 1 | plain bump with a creation mark | one rewind in `drop()` (LIFO) |
| `CPLUS_STL_POLICY_ARENA` | 2 | chained 4 KiB DataStack blocks | enclosing scope |
| `CPLUS_STL_POLICY_STACK` | 3 | one fixed block | fixed capacity; spills to the bump when full |

`is_full()` is meaningful for `STACK` only: it reports that the fixed block is
exhausted. CTL cannot be told that a plain-C allocation failed (its deque
`realloc` path writes through the result), so further growth spills to the
general DataStack bump instead of returning a null pointer. This keeps the
vendored C ABI and C layout sacred and avoids a false-fast benchmark or a
crash. The policy tag is a property of the C+ wrapper, never a change to a C
struct's size or alignment.

## API surface

Every class keeps the C++ names `push`, `top`, `pop`, `front`, `back`,
`empty`, `size` and adds `peek`, `len`, `is_empty`, `is_full`, `enqueue`,
`dequeue`, `max`, `first`, `last`, `clear`, `drop`. `stl_hive` additionally
exposes `insert`, `erase` and `contains`. Mutators return `0` on success and
`-1` when refused (empty container, out-of-range rank). A heap has no stable
index order, so `first`/`last` on `stl_priority_queue` drain and restore a
scratch heap inside the C ABI to report rank order.

| Example | Container | Policy | Verification |
| --- | --- | --- | --- |
| `adaptor_stack.cp` | CTL stack over deque | DATA_STACK | build + run, golden stdout |
| `adaptor_queue.cp` | CTL queue over deque | STACK (6144 bytes) | build + run, golden stdout |
| `adaptor_priority_queue.cp` | CTL pqueue over vector | ARENA | build + run, golden stdout |
| `adaptor_hive.cp` | CTL hive | SCOPE | build + run, golden stdout |

## Build and verify

```sh
sh tests/cplus_stl/run_adaptors.sh      # prints CPLUS_STL_ADAPTORS 4 4 0
```

Set `CPLUS_BIN` (or `CPLUS_BUILD_ROOT`) to override the compiler, which
defaults to `build-alpha/c+`. To build one example by hand from the repo root:

```sh
c+ examples/cplus_stl/adaptor_stack.cp --default --sanitize=none \
    -I. -Ithird_party/ctl -Iexamples/cplus_stl \
    adaptor_shim.o adaptor_shim_ops.o -o /tmp/adaptor_stack
```

The shim objects come from the gate script. CTL is plain C with raw
allocation, release-disabled assertions and no synchronisation; this extension
inherits those limits. The gate proves only header compilation, the C++ and
C+ API names, DataStack-backed execution and byte-exact stdout. It makes no
claim of production, live-game or thread-safety correctness.
