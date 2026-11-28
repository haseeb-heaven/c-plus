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
