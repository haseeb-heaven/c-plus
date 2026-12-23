#!/usr/bin/env python3
"""Permanent evidence for the opt-in ``--auto-runtime`` constructor (issue #309).

The rewriter emits, ahead of the first #line in the generated C::

  #if defined(CPLUS_AUTO_RUNTIME)
  extern void cplus_set_auto_runtime(int);
  static void __attribute__((constructor)) __cplus_auto_runtime_init(void) {
    cplus_set_auto_runtime(1);
  }
  #endif

The driver defines CPLUS_AUTO_RUNTIME=1 only for ``--auto-runtime`` builds, so
all other builds (LEGACY included) keep their previous bytes and behaviour.
Before issue #309 nothing defined ``cplus_set_auto_runtime``, so every build
with the flag failed at link time with ``Undefined symbols:
_cplus_set_auto_runtime``.  The runtime now defines it, switches violation
reporting into catchable mode, and only converts a violation into an exception
while a try frame is live.

Runtime cases come in pairs that use one opaque shape each, so static analysis
cannot fold the violation away and it is reached at run time:

  arithmetic (``volatile`` divisor through a function parameter) ->
  ``__cplus_checked_div_i64`` -> ``cplus_fatal`` (CPLUS_EXIT_ARITHMETIC = 110):
  1. no ``--auto-runtime``: fatal with the original exit code 110;
  2. ``--auto-runtime`` + try/catch: diagnostic printed, handler runs, code
     after the try runs (exact stdout asserted);
  3. ``--auto-runtime`` without a handler: still fatal with exit code 110.

  bounds (``volatile`` array index, the shape reported in issue #309) ->
  ``__cplus_bounds_check``, whose documented failure is an abort:
  4. ``--auto-runtime`` + try/catch: caught as exception 101, with a stable
     copy of the message readable in the handler;
  5. ``--auto-runtime`` without a handler: diagnostic printed, still aborts
     with exit 134, exactly as an un-flagged build of the same source does.

  6. inert control: a program with no violation prints byte-identical stdout
     and exits with its own code (3) with and without the flag.

Three structural checks complete the suite: the emitted C contains the guarded
constructor before its first #line, LEGACY byte preservation is unchanged, and
``cplus_set_auto_runtime`` is really defined in the runtime archive the driver
links — that last case is the loud failure the issue asks for if the symbol
ever disappears again (every other ``--auto-runtime`` case would then fail to
link, but this one names the cause).
Hard timeouts, no ``|| true``, exact stdout/exit assertions.

The .cp fixtures deliberately emit [CPLUS-ARITH] ("division by zero cannot be
excluded"): the opaque volatile divisor is exactly what keeps the violation
runtime-reachable instead of compile-time-folded. Since the default policy
promotes every C+ warning to an error (docs/LANGUAGE.md), those builds use
``--no-werror``, the documented diagnostic-only opt-out. It does not disable
the analysis or the runtime check; the warning is still printed and the runtime
path is still asserted below. The LEGACY control needs no opt-out: --legacy-c
does not promote warnings by default.
"""
import datetime
import json
import os
import platform
import re
import signal
import subprocess
import sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", "..", ".."))
BIN = os.environ.get("CPLUS_BIN", os.path.join(ROOT, "build", "c+"))
HERE = os.path.dirname(os.path.abspath(__file__))
FIX = os.path.join(HERE, "fixtures")
OUT = os.path.join(HERE, "results")
os.makedirs(OUT, exist_ok=True)

BUILD_TIMEOUT = 60
RUN_TIMEOUT = 10
EXPECTED_RC = 110  # CPLUS_EXIT_ARITHMETIC
EXPECTED_BOUNDS_RC = 101  # CPLUS_EXIT_BOUNDS
EXPECTED_ABORT_RC = 134  # __cplus_bounds_check aborts, with or without the flag
DIAGNOSTIC = "C+ runtime error: division by zero"
DIAGNOSTIC_BOUNDS_DETAIL = "index 5 is outside the bounds of 'a' (length 2)"
DIAGNOSTIC_BOUNDS = "C+ error: " + DIAGNOSTIC_BOUNDS_DETAIL
STDOUT_START = "start\n"
STDOUT_HANDLED = "start\ncaught 110\nafter try\n"
# ex.message carries the violation detail without the stderr "C+ error:" prefix.
STDOUT_BOUNDS_CAUGHT = ("start\ncaught 101\nmsg %s\nafter try\n" %
                        DIAGNOSTIC_BOUNDS_DETAIL)


def run(args, timeout):
    """Run a command with a hard timeout; never mask a failure."""
    return subprocess.run(args, stdout=subprocess.PIPE,
                          stderr=subprocess.PIPE, timeout=timeout)


def describe(result):
    return {"rc": result.returncode,
            "stdout": result.stdout.decode(errors="replace"),
            "stderr": result.stderr.decode(errors="replace")}


def add(rows, fails, name, ok, detail, **evidence):
    row = {"case": name, "status": "PASS" if ok else "FAIL", "detail": detail}
    row.update(evidence)
    rows.append(row)
    if not ok:
        fails.append(name)
    print("%-30s %s" % (name, row["status"]))
    if not ok:
        # The detail carries the evidence a failure needs; run_tests.sh echoes
        # this log, so a CI failure is diagnosable without the results file.
        print("    %s" % detail)
    return ok


def rc_matches(got, want):
    """An abort reached through a signal reports -SIGABRT (or 128+6) to the
    caller instead of the shell's 134; accept exactly those two spellings."""
    return got == want or (want == EXPECTED_ABORT_RC and got == -signal.SIGABRT)


def runtime_case(rows, fails, name, src, out_name, extra, want_rc, want_out,
                 want_diag=DIAGNOSTIC):
    """Build one fixture, run it, and assert exact rc and stdout."""
    exe = os.path.join(OUT, out_name)
    # The .cp fixtures intentionally warn (e.g. [CPLUS-ARITH]) so the failure is
    # reached at run time; --no-werror is the documented diagnostic-only
    # opt-out from the default warnings-as-errors policy.
    argv = [BIN, "build", "--default", "--sanitize=none", "--no-werror", *extra,
            os.path.join(FIX, src), "-o", exe]
    b = run(argv, BUILD_TIMEOUT)
    evidence = {"build_command": " ".join(argv), "build": describe(b)}
    if b.returncode != 0 or not os.path.exists(exe):
        add(rows, fails, name, False, "build failed (rc=%d)" % b.returncode,
            **evidence)
        return
    r = run([exe], RUN_TIMEOUT)
    evidence["run_command"] = exe
    evidence["run"] = describe(r)
    out = r.stdout.decode(errors="replace")
    err = r.stderr.decode(errors="replace")
    ok = (rc_matches(r.returncode, want_rc) and out == want_out and
          want_diag in err)
    add(rows, fails, name, ok,
        "rc=%d want=%d, stdout=%r want=%r, diagnostic=%s" %
        (r.returncode, want_rc, out, want_out, want_diag in err), **evidence)


def build(src, exe, extra):
    argv = [BIN, "build", "--default", "--sanitize=none", "--no-werror", *extra,
            os.path.join(FIX, src), "-o", exe]
    return argv, run(argv, BUILD_TIMEOUT)


def inert_case(rows, fails):
    """The flag must change nothing when no violation occurs."""
    plain_exe = os.path.join(OUT, "clean.bin")
    flagged_exe = os.path.join(OUT, "clean.auto.bin")
    argv_plain, plain_build = build("clean.cp", plain_exe, [])
    argv_flag, flag_build = build("clean.cp", flagged_exe, ["--auto-runtime"])
    evidence = {"build_command": " ".join(argv_flag),
                "plain_build_command": " ".join(argv_plain),
                "build": describe(flag_build), "plain_build": describe(plain_build)}
    if plain_build.returncode != 0 or flag_build.returncode != 0:
        add(rows, fails, "inert_without_violation", False,
            "build failed (plain rc=%d, flagged rc=%d)" %
            (plain_build.returncode, flag_build.returncode), **evidence)
        return
    plain = run([plain_exe], RUN_TIMEOUT)
    flagged = run([flagged_exe], RUN_TIMEOUT)
    evidence["run"] = describe(flagged)
    evidence["plain_run"] = describe(plain)
    same = (plain.returncode == flagged.returncode and
            plain.stdout == flagged.stdout and plain.stderr == flagged.stderr)
    ok = same and flagged.returncode == 3 and \
        flagged.stdout.decode(errors="replace") == "total 10\n"
    add(rows, fails, "inert_without_violation", ok,
        "plain rc=%d flagged rc=%d, stdout equal=%s, stderr equal=%s" %
        (plain.returncode, flagged.returncode,
         plain.stdout == flagged.stdout, plain.stderr == flagged.stderr),
        **evidence)


def symbol_case(rows, fails):
    """The runtime archive the driver links must really define the symbol."""
    lib = os.path.join(os.path.dirname(os.path.abspath(BIN)),
                       "libcplus_runtime.a")
    if not os.path.exists(lib):
        add(rows, fails, "runtime_defines_symbol", False,
            "missing runtime archive %s" % lib)
        return
    nm = run(["nm", "-g", lib], BUILD_TIMEOUT)
    text = nm.stdout.decode(errors="replace")
    defined = re.search(r"^[0-9a-fA-F]* T _?cplus_set_auto_runtime$", text,
                        re.M) is not None
    add(rows, fails, "runtime_defines_symbol", nm.returncode == 0 and defined,
        "archive=%s nm_rc=%d defined=%s" % (lib, nm.returncode, defined),
        nm_command="nm -g %s" % lib,
        matching_symbols=[ln for ln in text.splitlines()
                          if "auto_runtime" in ln])


def main():
    rows, fails = [], []
    if not os.path.exists(BIN):
        print("missing compiler binary: %s" % BIN)
        return 2

    # 1. Without --auto-runtime the violation keeps its exact C+ exit code.
    runtime_case(rows, fails, "fatal_without_auto_runtime", "no_handler.cp",
                 "no_handler.bin", [], EXPECTED_RC, STDOUT_START)

    # 2. With --auto-runtime and a live try frame: diagnostic + handler +
    #    continuation, with exact stdout.
    runtime_case(rows, fails, "handled_with_auto_runtime", "with_handler.cp",
                 "with_handler.bin", ["--auto-runtime"], 0, STDOUT_HANDLED)

    # 3. With --auto-runtime but no handler: no silent continuation.
    runtime_case(rows, fails, "fatal_without_handler_auto_runtime",
                 "no_handler.cp", "no_handler.auto.bin", ["--auto-runtime"],
                 EXPECTED_RC, STDOUT_START)

    # 4. Bounds violation (issue #309's shape) caught inside try/catch.
    runtime_case(rows, fails, "caught_bounds_auto_runtime", "bounds_caught.cp",
                 "bounds_caught.bin", ["--auto-runtime"], 0,
                 STDOUT_BOUNDS_CAUGHT, DIAGNOSTIC_BOUNDS)

    # 5. Same violation with the flag but no handler: still fatal.
    runtime_case(rows, fails, "fatal_bounds_without_handler_auto_runtime",
                 "bounds_no_handler.cp", "bounds_no_handler.auto.bin",
                 ["--auto-runtime"], EXPECTED_ABORT_RC, STDOUT_START,
                 DIAGNOSTIC_BOUNDS)

    # 6. The flag is inert when nothing is violated.
    inert_case(rows, fails)

    # 7. The runtime must define the entry point the rewriter calls.
    symbol_case(rows, fails)

    # 8. Structural check: guarded constructor is emitted before the first #line.
    gen = os.path.join(OUT, "with_handler.generated.c")
    argv = [BIN, "build", "--default", "--sanitize=none", "--no-werror",
            "--emit-c", gen, os.path.join(FIX, "with_handler.cp"), "-o",
            os.path.join(OUT, "with_handler.emit.bin")]
    b = run(argv, BUILD_TIMEOUT)
    generated = open(gen, "rb").read().decode(errors="replace") \
        if os.path.exists(gen) else ""
    guards = ("#if defined(CPLUS_AUTO_RUNTIME)",
              "extern void cplus_set_auto_runtime(int);",
              "static void __attribute__((constructor))",
              "cplus_set_auto_runtime(1);")
    first_line = generated.find("#line ")
    ctor = generated.find("__cplus_auto_runtime_init")
    ok = (b.returncode == 0 and all(g in generated for g in guards) and
          ctor != -1 and first_line != -1 and ctor < first_line)
    add(rows, fails, "constructor_before_first_line", ok,
        "build_rc=%d missing_guards=%s ctor@%d first_line@%d" %
        (b.returncode, [g for g in guards if g not in generated],
         ctor, first_line),
        build_command=" ".join(argv), build=describe(b))

    # 9. LEGACY bytes stay identical (the constructor block must not leak).
    legacy_src = os.path.join(FIX, "legacy_preserve.c")
    legacy_gen = os.path.join(OUT, "legacy_preserve.c")
    argv = [BIN, "build", "--legacy-c", "--sanitize=none", "--emit-c",
            legacy_gen, legacy_src, "-o", os.path.join(OUT, "legacy.bin")]
    b = run(argv, BUILD_TIMEOUT)
    raw = open(legacy_src, "rb").read()
    emitted = open(legacy_gen, "rb").read() if os.path.exists(legacy_gen) else b""
    m = re.match(rb'^#line \d+ "[^"]*"\n', emitted)
    bytes_equal = bool(m) and emitted[m.end():] == raw
    ok = b.returncode == 0 and bytes_equal
    add(rows, fails, "legacy_source_preserved", ok,
        "build_rc=%d prefix=%s bytes_equal=%s" %
        (b.returncode, bool(m), bytes_equal),
        build_command=" ".join(argv), build=describe(b))

    # Record the compiler relative to the checkout when it lives inside it, so
    # the committed evidence does not carry one machine's absolute paths.
    compiler = os.path.relpath(BIN, ROOT) if BIN.startswith(ROOT + os.sep) else BIN
    payload = {"generated": datetime.datetime.now(datetime.timezone.utc).isoformat(),
               "host": platform.platform(), "compiler": compiler,
               "expected_exit_code": EXPECTED_RC,
               "expected_bounds_exit_code": EXPECTED_BOUNDS_RC,
               "expected_abort_exit_code": EXPECTED_ABORT_RC,
               "cases": len(rows), "passed": len(rows) - len(fails),
               "failed": len(fails), "results": rows, "failures": fails}
    json.dump(payload, open(os.path.join(OUT, "summary.json"), "w"), indent=2)
    with open(os.path.join(OUT, "summary.txt"), "w") as f:
        f.write("C+ --auto-runtime evidence\n%s\nc+ %s\n\n" %
                (payload["host"], payload["compiler"]))
        for row in rows:
            f.write("%-30s %s\n" % (row["case"], row["status"]))
            f.write("  %s\n" % row["detail"])
        f.write("\ncases: %d, passed: %d, failed: %d\n" %
                (payload["cases"], payload["passed"], payload["failed"]))
        for name in fails:
            f.write("FAIL %s\n" % name)
    print("auto_runtime: %d cases, %d failures" % (len(rows), len(fails)))
    return 1 if fails else 0


if __name__ == "__main__":
    sys.exit(main())
