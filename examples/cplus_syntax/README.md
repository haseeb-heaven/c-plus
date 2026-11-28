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

## C+ syntax examples (031-040)

Ten standalone snippets covering exceptions, recoverable errors and the C ABI
boundary. All ten are built and run, then their stdout is compared
byte-for-byte with a golden file.

| File | Feature | Verification | Golden output |
| --- | --- | --- | --- |
| C+_031_TrySingleCatch.cp | one try frame with a single Exception handler and an integer throw | build + run | TRY before / TRY caught 31 single-handler / TRY after |
| C+_032_NestedTryCatch.cp | nested try frames with a bare rethrow from the inner handler | build + run | NEST enter / NEST inner 41 / NEST outer 41 / NEST leave |
| C+_033_ThrowCustomValue.cp | throw codes taken from two custom fault records | build + run | VALUE 73 over-voltage / VALUE 74 device-offline |
| C+_034_CatchAll.cp | catch-all handler for integer and string throws | build + run | ALL before / ALL integer 91 / ALL text 1 catch-all-message / ALL after |
| C+_035_ErrorTypeStatus.cp | stdlib error type with code, category, message and status return | build + run | STATUS bad rc=-1 failed=1 code=101 category=2 what=length-too-large / STATUS good rc=0 failed=0 ok=1 length=3 |
| C+_036_ErrorCategoryMessage.cp | inferred vs explicit error categories, stdlib_category_name() | build + run | CATEGORY inferred kind=memory code=107 what=out-of-memory / CATEGORY explicit kind=io code=109 what=read-failed / CATEGORY cleared ok=1 kind=ok |
| C+_037_StdlibOkPattern.cp | three-way STDLIB_OK / STDLIB_EOF / STDLIB_FAIL status pattern | build + run | READ 2 rc=0 ok=1 / READ 0 rc=1 ok=1 / READ -1 rc=-1 ok=0 what=negative-length |
| C+_038_SafeCAbiWrapper.cp | C+ class wrapping a plain C struct with unchanged layout | build + run | ABI count=7 accepted=1 rejected=0 bytes=8 |
| C+_039_GfxNuklearFacade.cp | stdlib/gfx_nuklear.hp facade with plain-C stub backend | build + run, CPATH=stdlib/nuklear | NUKLEAR frames=2 events=5 clicks=4 label=nuklear-ok quit=0 |
| C+_040_GfxMicrouiFacade.cp | stdlib/gfx_microui.hp facade with plain-C stub backend | build + run, CPATH=stdlib/microui | MICROUI frames=2 events=6 calc=42 quit=0 |

Build and run any one of them from the repository root:

    c+ examples/cplus_syntax/C+_031_TrySingleCatch.cp --default --sanitize=none -o /tmp/syn
    /tmp/syn

Examples 039 and 040 include facade headers whose plain-C ABI headers live in
stdlib/nuklear and stdlib/microui; the gate puts both on the include path:

    CPATH=$PWD/stdlib/nuklear:$PWD/stdlib/microui c+ examples/cplus_syntax/C+_039_GfxNuklearFacade.cp --default --sanitize=none -o /tmp/syn

Run all ten gates with:

    sh tests/cplus_syntax/run_31_40.sh

The final line is "CPLUS_SYNTAX_31_40 <cases> <pass> <fail>". Set CPLUS_BIN to
override the compiler (default build-alpha/c+) or CPLUS_BUILD_ROOT to override
the checkout root. Golden stdout files live in tests/cplus_syntax/expected_31_40/.
