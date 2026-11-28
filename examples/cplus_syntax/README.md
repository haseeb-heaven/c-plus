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
## More advanced C+ syntax examples (011-020)

Ten additional standalone snippets covering C+ ownership, views, containers,
error handling, exceptions, scratch memory, checked accesses, composition,
built-in printing and the C ABI boundary. All ten are built and run, then their
stdout is compared byte-for-byte with a golden file.

| File | Feature | Verification | Golden output |
| --- | --- | --- | --- |
| C+_011_OwnershipTransfer.cp | cplus_transfer_ownership / stdlib_transfer_ownership, stale borrow after move | build + run | OWNER stale=1 value=31 source_empty=1 |
| C+_012_SliceSubstring.cp | Slice(T) string_view over a checked string substring | build + run | SLICE window=4 text=Beta utf8=1 refused=1 |
| C+_013_VectorRaii.cp | Vec(T)-style vector class push/pop, RAII drop() | build + run | size 1 popped 22 / RAII drop 1 |
| C+_014_ErrorStatus.cp | error with category, code, message and early-return status | build + run | fail rc=-1 code=102 category=1 what=null-input / ok rc=0 count=7 ok=1 |
| C+_015_CustomException.cp | try / throw / catch with a custom exception record | build + run | custom before / custom caught 73 quota-exceeded / custom done |
| C+_016_NestedDatastack.cp | nested scratch scopes and automatic rewind | build + run | outer used 16 / inner used 32 / after inner 16 / after outer 0 |
| C+_017_CheckedSubscripts.cp | explicit cplus_check_index / cplus_check_bounds | build + run | index 2 -> 70 / bounds 8 of 16 ok |
| C+_018_CompositionDrop.cp | class composition with a nested resource and chained drop() | build + run | reading 7 x 3 / outer drop 21 / inner drop 7 |
| C+_019_PrintFormatting.cp | print() with multiple types and no format string | build + run | label sensor count 3 weight 12.5 / grade B ready 1 length 6 / mixed 3 + 12.5 = 15.5 |
| C+_020_CabiWrapper.cp | safe class wrapper over a plain C struct, layout unchanged | build + run | WRAPPER sum=14 x=5 y=9 struct_bytes=8 / wrapper drop 14 |

Build and run any one of them from the repository root:

    c+ examples/cplus_syntax/C+_011_OwnershipTransfer.cp --default --sanitize=none -o /tmp/syn
    /tmp/syn

Run all ten gates with:

    sh tests/cplus_syntax/run_more.sh

The final line is "CPLUS_SYNTAX_MORE <cases> <pass> <fail>". Set CPLUS_BIN to
override the compiler (default build-alpha/c+) or CPLUS_BUILD_ROOT to override
the checkout root. Golden stdout files live in tests/cplus_syntax/expected_more/.
