#!/usr/bin/env python3
"""Deterministic regression: runtime bounds check for function-pointer arrays.

A function-pointer typedef alias is declared inside declarator parentheses
(`typedef void (*handler_fn)(void);`).  When scoped array extents were
introduced, the alias was not recognised as a type name, so `dispatch[cmd]`
lost its C+ bounds guard and only Clang UBSan reported the trap.  This suite
builds with --no-sanitize so the C+ diagnostic is the only possible source.

Run: CPLUS_BIN=/path/to/c+ python3 tests/compiler/rewriter_dispatch_bounds/run_suite.py
"""
import os
import subprocess
import sys
import tempfile

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", "..", ".."))
BIN = os.environ.get("CPLUS_BIN", os.path.join(ROOT, "build", "c+"))
SUM = {"pass": 0, "fail": 0}


def check(name, ok, detail=""):
    SUM["pass" if ok else "fail"] += 1
    print(("  ok   " if ok else "  FAIL ") + name +
          ("" if ok else ": " + detail))


def run(argv, env=None, timeout=60):
    p = subprocess.run(argv, stdout=subprocess.PIPE, stderr=subprocess.PIPE,
                       timeout=timeout, check=False, env=env)
    return p.returncode, p.stdout.decode(errors="replace"), p.stderr.decode(errors="replace")


SOURCE = r"""
#include <stdio.h>
#include <stdlib.h>
typedef void (*handler_fn)(void);
static void op_nop(void) { puts("NOP"); }
static void op_read(void) { puts("READ"); }
static void op_exit(void) { puts("EXIT"); }
int main(void) {
    handler_fn dispatch[] = { op_nop, op_read, op_exit };
    const char *env = getenv("CPLUS_DISPATCH_INDEX");
    volatile size_t cmd = env ? (size_t)strtoul(env, 0, 10) : 5556u;
    dispatch[cmd]();
    return 0;
}
"""


def main():
    if not os.path.exists(BIN):
        print("missing c+ binary at " + BIN, file=sys.stderr)
        return 2
    with tempfile.TemporaryDirectory(prefix="cplus-dispatch-bounds-") as td:
        src = os.path.join(td, "dispatch.c")
        low = os.path.join(td, "dispatch.lowered.c")
        exe = os.path.join(td, "dispatch.bin")
        with open(src, "w") as f:
            f.write(SOURCE)
        rc, _, err = run([BIN, "build", "--strict", "--no-sanitize",
                          "--no-werror", "--emit-c", low, src, "-o", exe])
        check("build", rc == 0, "rc=%d %s" % (rc, err[:300]))
        if rc != 0:
            return 1
        with open(low) as f:
            lowered = f.read()
        guard = 'dispatch[__cplus_bounds_check((size_t)(cmd), 3, "dispatch")]()'
        check("instrumented guard", guard in lowered,
              "expected %r in lowered C" % guard)
        # No sanitizer is linked: the trap must be C+ alone.
        rc, out, err = run([exe])
        check("out-of-range traps in C+",
              rc != 0 and "outside the bounds of 'dispatch'" in err and
              "runtime error:" not in err,
              "rc=%d out=%r err=%r" % (rc, out[:120], err[:200]))
        env = dict(os.environ)
        env["CPLUS_DISPATCH_INDEX"] = "1"
        rc, out, err = run([exe], env=env)
        check("in-range runs", rc == 0 and out == "READ\n",
              "rc=%d out=%r err=%r" % (rc, out[:120], err[:200]))
    print("\nrewriter_dispatch_bounds: %d checks, %d passed, %d failed" %
          (sum(SUM.values()), SUM["pass"], SUM["fail"]))
    return 1 if SUM["fail"] else 0


if __name__ == "__main__":
    sys.exit(main())
