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
