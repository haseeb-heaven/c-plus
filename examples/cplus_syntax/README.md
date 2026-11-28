## print() vs println()

`print(...)` writes its arguments to stdout **without** a trailing newline.
`println(...)` writes the same argument list **and** appends `\n`. Use
`println()` for ordinary line-oriented output; use `print()` when several
calls build one line, or when you want to choose the line ending yourself.
Both are format-free builtins: no `%` placeholders and no `&` on arguments.

`C+_002_PrintScan.cp` is the teaching example for both forms. Its `print()`
call starts a line, its `println()` call appends the rest of that line and
ends it, so the golden output for those two calls is a single line:

    print("label=", label, "n=", n, "ratio=", ratio);  /* no newline */
    println(" flag", flag, "char", ch);               /* ends the line */

All other runnable snippets use `println()` where their golden output expects
a line ending.

## Advanced C+ syntax examples (006-010)

Small, standalone snippets covering advanced new C+ syntax only. Files 006,
007, 008 and 010 are built and run; file 009 is a check-only diagnostic probe.

| File | Feature | Verification | Golden output |
| --- | --- | --- | --- |
| C+_006_TryCatch.cp | try / catch / throw with Exception, nested try frame | build + run | start / inner 42 / middle / outer 1 boom / done |
| C+_007_GenericViews.cp | Vec(T) / Slice(T) style generic wrappers, stdlib string_view | build + run | GEN 2 22 11 alpha 5 1 -1 |
| C+_008_SafeFfi.cp | stdlib/gfx_nuklear.hp facade, plain-C ABI boundary with local C stubs | build + run, CPATH=stdlib/nuklear | FFI frames=1 events=3 clicks=2 name=ok quit=0 |
| C+_009_CheckedArithmetic.cp | cplus_checked arithmetic, CPLUS-ARITH diagnostics under --default / --strict | c+ check only, no link | warning vs error for overflow in add_checked |
| C+_010_SafetyModes.cp | stdlib .hp RAII + error-return (error type, STDLIB_OK / STDLIB_FAIL) | build + run | SAFE fail rc=-1 code=101 category=5 what=refused / SAFE ok rc=0 ok=1 text=alpha size=5 |

Build and run a runnable snippet from the repository root:

    c+ examples/cplus_syntax/C+_006_TryCatch.cp --default --sanitize=none -o /tmp/syn
    /tmp/syn

File 008 includes the facade header; its plain-C ABI header lives in
stdlib/nuklear, so that directory must be on the include path:

    CPATH=$PWD/stdlib/nuklear c+ examples/cplus_syntax/C+_008_SafeFfi.cp --default --sanitize=none -o /tmp/syn

File 009 is deliberately not linked: its expected output is the checker text.

    c+ check --default examples/cplus_syntax/C+_009_CheckedArithmetic.cp
    c+ check --strict examples/cplus_syntax/C+_009_CheckedArithmetic.cp

Run all five gates with:

    sh tests/cplus_syntax/run_advanced.sh

The final line is "CPLUS_SYNTAX_ADV <cases> <pass> <fail>". Set CPLUS_BIN to
override the compiler (default build-alpha/c+) or CPLUS_BUILD_ROOT to override
the checkout root.


## Memory and RAII syntax examples (021-030)

Small, standalone snippets covering allocation, ownership and RAII. All ten
are built with `--default --sanitize=none`, run, and compared byte-for-byte
with their golden stdout.

| File | Feature | Verification | Golden output |
| --- | --- | --- | --- |
| C+_021_ManagedRelease.cp | managed-heap `cplus_new` with explicit `cplus_release` | build + run | ALLOC bytes=4 value=41 / RELEASE live_restored=1 |
| C+_022_ArrayLoopInit.cp | `cplus_new_array`, loop init, automatic drop | build + run | ARRAY len=4 sum=10 first=1 last=4 |
| C+_023_NestedScratchRewind.cp | nested `stdlib_scratch_enter` / `leave` rewind marks | build + run | REWIND outer=32 inner=64 after_inner=32 after_outer=0 sum=1931 |
| C+_024_ChainedDatastack.cp | chained datastack spill blocks and scope drop | build + run | CHAIN spilled=1 live=1 stale=1 reused=1 |
| C+_025_ArenaToken.cp | `stdlib_arena_take_checked` + token validation and rewind refusal | build + run | TOKEN valid=1 value=77 rewind_refused=1 stale=1 released=1 rewind=1 used=0 |
| C+_026_MemPoolSlots.cp | `stdlib_mem_pool` slot alloc, checked release and reuse | build + run | POOL live=2 peak=2 reused=1 zeroed=1 double_free_refused=1 |
| C+_027_StringBuilderRaii.cp | stdlib `string` builder with idempotent RAII `drop` | build + run | BUILD text=alphabetagamma size=14 append=1 |
| C+_028_VectorPushPop.cp | push/pop vector with a dynamic buffer and RAII `drop` | build + run | VEC size=2 popped=30 rc=0 first=10 / VEC drop size=2 capacity=4 |
| C+_029_FileHandleRaii.cp | owned `file_temp` drop vs borrowed stdout drop | build + run | FILE open=1 wrote=1 read=0 text=hello closed=1 / BORROW stdout_open=1 |
| C+_030_NoHeapOptIn.cp | `CPLUS_NO_HEAP` opt-in: scoped, arena and pool only | build + run | NOHEAP stack=1 sum=6 / NOHEAP arena=1 value=64 / NOHEAP pool=1 slot=5 |

Build and run a runnable snippet from the repository root:

    c+ examples/cplus_syntax/C+_021_ManagedRelease.cp --default --sanitize=none -o /tmp/syn
    /tmp/syn

Run all ten gates with:

    sh tests/cplus_syntax/run_21_30.sh

The final line is "CPLUS_SYNTAX_21_30 <cases> <pass> <fail>". Set CPLUS_BIN
or CPLUS_BUILD_ROOT to override the compiler.

## CTL (vendored C containers) syntax examples (051-055)

Small C+ snippets that consume the vendored header-only CTL containers under
`third_party/ctl/`, with **no heap allocation**.  Each container is owned by
a C+ `class` whose `drop()` releases its handle once (guarded by a
`released` flag).  All five are compared byte-for-byte with golden stdout.

| File | Feature | Verification | Golden output |
| --- | --- | --- | --- |
| C+_051_CTLVector.cp | `vec_int` in a RAII wrapper; `checked_at()` checked API | build + run | VECTOR size 3 first 10 middle 20 last 30 / CHECKED index_3 missing / VECTOR dropped 1 |
| C+_052_CTLString.cp | `str` in a RAII wrapper; `str_c_str()` across the C ABI | build + run | STRING length 6 text abcdef / C_ABI prefix=abc / STRING dropped 1 |
| C+_053_CTLDeque.cp | `deq_int` rolling window; window size from a DataStack slot | build + run | DEQUE size 3 first 2 last 4 / DEQUE sum 9 / DEQUE dropped 1 |
| C+_054_CTLMap.cp | `map_KeyValue` in a RAII wrapper; `checked_get()` status wrapper | build + run | MAP size 2 / MAP found key 7 value 70 / MAP checked missing 1 / MAP dropped 1 |
| C+_055_CTLScopedHybrid.cp | durable `vec_int` below the mark, scratch bonus above it | build + run | HYBRID scratch bonus 2 top_restored 1 / HYBRID durable 2 1 2 / HYBRID dropped 1 |

CTL is vendored plain C and calls the C allocator directly from its headers;
it has no allocator macros of its own.  A thin C ABI shim
(`ctl_datastack_shim.cp`) is therefore built **once** in `--legacy-c` mode:
it pre-includes `stdlib/datastack.hp` + `stdlib/scoped_mem.hp`, defines
`malloc`/`calloc`/`realloc` macros that map to `stdlib_datastack_alloc`,
and makes `free` a no-op.  All CTL storage is a DataStack bump, reclaimed by a
`stdlib_scratch_scope` rewind (one store), never by per-object frees.  The
plain-C header `ctl_datastack_shim.h` publishes only opaque handles, so the
five example sources contain no allocator calls and no raw CTL pointers.

The examples themselves build in normal `--default` mode; the C ABI and the
C layout of every CTL container are unchanged.  In 055 the durable vector sits
below the inner scratch mark and survives its rewind, while the scratch bonus
is reclaimed.

Build and run one snippet from the repository root (the shim object is built
once by the gate script; the command below assumes `ctl_shim.o` exists):

    c+ examples/cplus_syntax/C+_051_CTLVector.cp --default --sanitize=none \
        -I. -Ithird_party/ctl ctl_shim.o -o /tmp/syn
    /tmp/syn

Run all five gates with:

    sh tests/cplus_syntax/run_ctl.sh

The final line is "CPLUS_SYNTAX_CTL <cases> <pass> <fail>". Set CPLUS_BIN
or CPLUS_BUILD_ROOT to override the compiler.

## Modern types syntax examples (056-060)

Modern C+ types are ordinary value objects.  The `cplus_new_*` family is an
internal allocation primitive used *inside* the standard library; user code
never calls it directly.  Construction and growth are written as plain method
calls, and ownership is released automatically at scope exit:

    string name = string("text");
    vector numbers = vector();
    Vec3d point = Vec3d(1.0, 2.0, 3.0);

`stdlib/vec_math.hp` is header-only: `Vec2d` and `Vec3d` are exactly two or
three doubles (checked with `_Static_assert`), hold no pointers, and allocate
nothing.  `string` and `vector` keep their buffers inside the C+ classes, so
the examples below show no raw allocation, pointer arithmetic or manual
release.  `print()` emits no newline; `println()` appends one.

| File | Feature | Verification | Golden output |
| --- | --- | --- | --- |
| C+_056_Vec3d.cp | Vec3d construction, add/subtract/scale/dot/cross/length/normalize | build + run | POSITION 10 44.5 55.6 / ADD 11 46.5 58.6 / CROSS 22.3 25.6 -24.5 / NORMAL 0.6 0.8 0 |
| C+_057_Vec2d.cp | Vec2d construction and 2D value math | build + run | VELOCITY 3 4 / DOT 11 / LENGTH 5 / NORMAL 0.6 0.8 |
| C+_058_StringModern.cp | `string` literal, size(), c_str(), append(), compare() | build + run | TEXT Hello, world SIZE 12 CMP 0 APPEND 1 / FIND 7 |
| C+_059_VectorModern.cp | `vector` push_back(), at(), size(), indexed iteration | build + run | COUNT 3 MIDDLE 20 / ITEM 0 10 / ITEM 1 20 / ITEM 2 30 / SUM 60 |
| C+_060_ModernNoRawAlloc.cp | internal allocation only; ordinary constructor/method calls | build + run | LABEL modern SIZE 6 / VALUES 3 FIRST 7 LAST 9 |

Build and run one snippet from the repository root:

    c+ examples/cplus_syntax/C+_056_Vec3d.cp --default --no-werror \
        --sanitize=none -I. -o /tmp/syn
    /tmp/syn

Run all five gates with:

    sh tests/cplus_syntax/run_modern_types.sh

The final line is "CPLUS_SYNTAX_MODERN <cases> <pass> <fail>". Set CPLUS_BIN
or CPLUS_BUILD_ROOT to override the compiler.  The gate uses `--no-werror`
because `stdlib/vector.hp` currently emits one pre-existing lifetime
diagnostic under the default policy; that warning is still printed to the
build log, and every binary's stdout is compared byte-for-byte with its
golden file.

## Checked optional syntax examples (061-063)

C++ `std::optional<T>` template syntax is NOT supported: C+ has no templates or
namespaces, and it rejects new keywords and Goose syntax. `stdlib/optional.hp`
supplies four concrete C+ equivalents instead — `optional_int`,
`optional_double`, `optional_cstr` (borrowed text) and `optional_string`
(owned `string`). Each is a wrapper struct with the presence flag stored
out-of-band; the payload types and their C ABI layouts are unchanged.
`nullopt` is a `static const int` sentinel (0), the C+ stand-in for
`std::nullopt`. Because a C+ class lowers to one constructor function,
`optional_*_present(...)` and `optional_*_absent()` are the present/absent
constructor factories.

| File | Feature | Verification | Golden output |
| --- | --- | --- | --- |
| C+_061_OptionalInt.cp | `optional_int` present/absent, has_value/value/value_or/reset | build + run | PRESENT 1 8080 8080 / MISSING 0 -1 / RESET 0 0 |
| C+_062_OptionalString.cp | `optional_string` owned text, borrowed views, deep copy, reset | build + run | NAME 1 Haseeb Haseeb / BLANK 0 anonymous / COPY Haseeb / RESET 0 0 |
| C+_063_Nullopt.cp | `nullopt` sentinel with `optional_double` and `optional_cstr` | build + run | SENTINEL 0 1 7 / TEMPERATURE 1 21.5 21.5 0 / LABEL 1 sensor sensor unknown / RESET 1 1 |

Build and run one snippet from the repository root:

    c+ examples/cplus_syntax/C+_061_OptionalInt.cp --default --no-werror \
        --sanitize=none -I. -o /tmp/syn
    /tmp/syn

Run all three gates with:

    sh tests/cplus_syntax/run_optional.sh

The final line is "CPLUS_SYNTAX_OPTIONAL <cases> <pass> <fail>". Set CPLUS_BIN
or CPLUS_BUILD_ROOT to override the compiler.

## Whitespace split and `vector_string` (064)

C++ template syntax `vector<string>` is NOT_SUPPORTED: this compiler has no
templates, namespaces or references. The C+ spelling is the concrete class
`vector_string` from `stdlib/vector_string.hp`, a fixed-capacity inline array
of `string` values with no `malloc`/`realloc`/`free`. It provides
`push_back`, `size()`/`len()`, `at(index)`, `first()`, `last()`,
`is_empty()`, `clear()` and `drop()`. `at(index)` returns a read-only
`string` value that borrows the vector's inline bytes; bind it to a local
before calling `c_str()`, because a method call on a returned class value is
not lowered by the rewriter.

| File | Feature | Verification | Golden output |
| --- | --- | --- | --- |
| C+_064_SplitWhitespace.cp | `text.split_whitespace()` returns `vector_string`; `len()`/`at(index)` | build + run | COUNT 4 EMPTY 0 CAPACITY 16 / FIRST This LEN 4 / ... / TOTAL 12 |

Build and run the snippet from the repository root:

    c+ examples/cplus_syntax/C+_064_SplitWhitespace.cp --default \
        --sanitize=none -I. -o /tmp/syn
    /tmp/syn

Run the gate with:

    sh tests/cplus_syntax/run_split_words.sh

The final line is "CPLUS_SYNTAX_SPLIT_WORDS <cases> <pass> <fail>". Set
CPLUS_BIN or CPLUS_BUILD_ROOT to override the compiler.
