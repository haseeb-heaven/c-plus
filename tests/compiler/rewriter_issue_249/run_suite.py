#!/usr/bin/env python3
"""Deterministic regressions for CPlusRewriter issue #249.

Dynamic allocation lengths were matched by identifier spelling and source
order only.  A same-named allocation in an earlier function could therefore
supply the bound for a range-for in a later function, iterating far past the
local allocation.  These cases check that each lowered loop and each .len
use the innermost visible declaration, including aliases and nested blocks.
The fixed-array (#236) path is also rechecked so it stays scope-resolved.

Run: CPLUS_BIN=/path/to/c+ python3 tests/compiler/rewriter_issue_249/run_suite.py
"""
import os
import re
import subprocess
import sys
import tempfile

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", "..", ".."))
BIN = os.environ.get("CPLUS_BIN", os.path.join(ROOT, "build", "c+"))
SUM = {"pass": 0, "fail": 0}
BOUND = re.compile(r"__cplus_range_i\d+ < \(\((\d+)\)\)")


def check(name, ok, detail=""):
    SUM["pass" if ok else "fail"] += 1
    print(("  ok   " if ok else "  FAIL ") + name +
          ("" if ok else ": " + detail))


def run(argv, timeout=90):
    p = subprocess.run(argv, stdout=subprocess.PIPE, stderr=subprocess.PIPE,
                       timeout=timeout, check=False)
    return p.returncode, p.stdout.decode(errors="replace"), p.stderr.decode(errors="replace")


SMALL_FIRST = r'''
#include <stdio.h>
#include "cplus/cplus.h"
static void small(void) {
  int *items = cplus_new_array(int, 1);
  _Static_assert(items.len == 1, "small .len must use the local allocation");
  items[0] = 7;
  int sum = 0;
  for (int item : items) { sum += item; }
  printf("small=%zu sum=%d\n", (size_t)items.len, sum);
}
static void large(void) {
  int *items = cplus_new_array(int, 8);
  _Static_assert(items.len == 8, "large .len must use the local allocation");
  for (size_t k = 0; k < 8; ++k) items[k] = (int)k;
  int sum = 0;
  for (int item : items) { sum += item; }
  printf("large=%zu sum=%d\n", (size_t)items.len, sum);
}
int main(void) { small(); large(); return 0; }
'''

LARGE_FIRST = r'''
#include <stdio.h>
#include "cplus/cplus.h"
static void large(void) {
  int *items = cplus_new_array(int, 8);
  _Static_assert(items.len == 8, "large .len must use the local allocation");
  for (int item : items) { (void)item; }
  printf("large=%zu\n", (size_t)items.len);
}
static void small(void) {
  int *items = cplus_new_array(int, 1);
  _Static_assert(items.len == 1, "small .len must use the local allocation");
  for (int item : items) { (void)item; }
  printf("small=%zu\n", (size_t)items.len);
}
int main(void) { large(); small(); return 0; }
'''

NESTED = r'''
#include <stdio.h>
#include "cplus/cplus.h"
static void f(void) {
  int *items = cplus_new_array(int, 8);
  {
    int *items = cplus_new_array(int, 2);
    _Static_assert(items.len == 2, "inner declaration wins");
    for (int v : items) { (void)v; }
    printf("inner=%zu\n", (size_t)items.len);
  }
  _Static_assert(items.len == 8, "outer declaration resumes after the block");
  for (int v : items) { (void)v; }
  printf("outer=%zu\n", (size_t)items.len);
}
int main(void) { f(); return 0; }
'''

ALIASES = r'''
#include <stdio.h>
#include "cplus/cplus.h"
static void small(void) {
  int *items = cplus_new_array(int, 1);
  int *q = items;
  _Static_assert(q.len == 1, "alias must follow the local allocation");
  q[0] = 5;
  int sum = 0;
  for (int v : q) { sum += v; }
  printf("small=%d\n", sum);
}
static void large(void) {
  int *items = cplus_new_array(int, 8);
  int *q = items;
  _Static_assert(q.len == 8, "alias must follow the local allocation");
  for (int k = 0; k < 8; ++k) q[k] = 1;
  int sum = 0;
  for (int v : q) { sum += v; }
  printf("large=%d\n", sum);
}
int main(void) { small(); large(); return 0; }
'''

FIXED_236 = r'''
#include <stdio.h>
static void small(void) { int buf[4] = {0}; printf("small=%d\n", (int)buf.len); }
static void large(void) { int buf[16] = {0}; printf("large=%d\n", (int)buf.len); }
int main(void) { small(); large(); return 0; }
'''

# (name, source, extra flags, expected range-for bounds or None,
#  required lowered-C substrings, forbidden substrings, expected stdout or None)
CASES = [
    ("issue249_small_then_large", SMALL_FIRST, ["--strict"], [1, 8], [],
     ["__cplus_range_i0 < ((8))", "__cplus_range_i1 < ((1))"],
     "small=1 sum=7\nlarge=8 sum=28\n"),
    ("issue249_large_then_small", LARGE_FIRST, ["--legacy-c"], [8, 1], [],
     ["__cplus_range_i0 < ((1))", "__cplus_range_i1 < ((8))"], None),
    ("issue249_nested_scopes", NESTED, ["--legacy-c"], [2, 8], [],
     ["__cplus_range_i0 < ((8))", "__cplus_range_i1 < ((2))"], None),
    ("issue249_alias_same_name", ALIASES, ["--strict"], [1, 8], [],
     ["__cplus_range_i0 < ((8))", "__cplus_range_i1 < ((1))",
      "cplus_alloc_count(q"], "small=5\nlarge=8\n"),
    ("issue236_fixed_arrays_preserved", FIXED_236, ["--strict"], None,
     ["buf", "(4)", "(16)"], [], "small=4\nlarge=16\n"),
]


def check_case(td, name, source, flags, bounds, contain, absent, stdout):
    cp = os.path.join(td, name + ".cp")
    c = os.path.join(td, name + ".lowered.c")
    exe = os.path.join(td, name + ".bin")
    with open(cp, "w") as f:
        f.write(source.lstrip("\n"))
    rc, _, err = run([BIN, "build", cp] + flags +
                     ["--no-sanitize", "--no-werror", "--emit-c", c, "-o", exe])
    check(name + " build", rc == 0, "rc=%d %s" % (rc, err[:400]))
    if rc != 0:
        return
    with open(c) as f:
        lowered = f.read()
    if bounds is not None:
        actual = [int(v) for v in BOUND.findall(lowered)]
        check(name + " loop bounds", actual == bounds,
              "expected %r, got %r" % (bounds, actual))
    check(name + " extents", all(s in lowered for s in contain) and
          not any(s in lowered for s in absent),
          "required %r, forbidden %r" % (contain, absent))
    if stdout is not None:
        rc, out, err = run([exe], timeout=30)
        check(name + " runs", rc == 0 and out == stdout,
              "rc=%d out=%r err=%r" % (rc, out[:200], err[:200]))


def main():
    if not os.path.exists(BIN):
        print("missing c+ binary at " + BIN, file=sys.stderr)
        return 2
    with tempfile.TemporaryDirectory(prefix="cplus-issue249-") as td:
        for case in CASES:
            check_case(td, *case)
    print("\nrewriter_issue_249: %d checks, %d passed, %d failed" %
          (sum(SUM.values()), SUM["pass"], SUM["fail"]))
    return 1 if SUM["fail"] else 0


if __name__ == "__main__":
    sys.exit(main())
