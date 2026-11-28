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
