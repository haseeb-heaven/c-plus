#!/usr/bin/env python3
"""Deterministic regressions for compiler issue #244.

Two root causes are covered:

* `+`/`-` were split left-to-right, giving right-associative evaluation.
  `10 - 7 + i` folded to `10 - (7 + i)` instead of `(10 - 7) + i`, so a
  while-loop induction index past the array extent slipped past both the AST
  checker and StaticBoundsCheck.
* In the CFG walk, a braceless `then` left afterThen already at the `else`
  token; a second nextSig() stepped over `else`, so its body was walked with
  the joined (Unknown) null fact and definite NULL dereferences were missed.

Every case is compiled with `c+ -fsyntax-only --sanitize=none`.  `reject=True` means
the case must fail with the expected diagnostic; `reject=False` means it must
compile cleanly.  No game assets, network or live injection needed.

Usage:
    CPLUS_BIN=/path/to/c+ python3 tests/compiler/static_bounds_issue_244/run_suite.py
    CPLUS_BIN=/path/to/c+ python3 tests/compiler/static_bounds_issue_244/run_suite.py while_right_assoc_oob_reject
"""
import os
import subprocess
import sys
import tempfile

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", "..", ".."))
BIN = os.environ.get("CPLUS_BIN", os.path.join(ROOT, "build", "c+"))
PASS = 0
FAIL = 0

# (name, should_reject, source, required diagnostic fragment)
CASES = [
    ("while_right_assoc_oob_reject", True, r'''
int main(void) {
  int a[4] = {0};
  int i = 0;
  while (i < 4) {
    a[10 - 7 + i] = 1; /* (10-7)+i reaches a[6] on an int[4] */
    i++;
  }
  return a[0];
}
''', "from while-loop induction is out of bounds"),

    ("while_right_assoc_in_bounds_ok", False, r'''
int main(void) {
  int a[8] = {0};
  int i = 0;
  while (i < 4) {
    a[10 - 7 + i] = 1; /* max index 6, inside int[8] */
    i++;
  }
  return a[0];
}
''', ""),

    ("const_right_assoc_oob_reject", True, r'''
int main(void) {
  int a[4] = {0};
  a[10 - 7 + 2] = 1; /* (10-7)+2 == 5, outside int[4] */
  return a[0];
}
''', "constant array index 5 is outside the bounds of 'a'"),

    ("const_right_assoc_in_bounds_ok", False, r'''
int main(void) {
  int a[8] = {0};
  a[10 - 7 + 2] = 1; /* 5 is inside int[8] */
  return a[0];
}
''', ""),

    ("braceless_else_null_reject", True, r'''
int main(void) {
  int x = 0;
  int *p = 0;
  if (p != 0)
    x = 1;
  else
    x = *p; /* definite NULL dereference on the false branch */
  return x;
}
''', "definite null dereference of 'p'"),

    ("braceless_else_nonnull_ok", False, r'''
int main(void) {
  int x = 0;
  int *p = 0;
  if (p == 0)
    x = 1;
  else
    x = *p; /* non-NULL on the false branch */
  return x;
}
''', ""),

    ("braced_else_null_reject", True, r'''
int main(void) {
  int x = 0;
  int *p = 0;
  if (p != 0) {
    x = 1;
  } else {
    x = *p; /* braced form must keep working */
  }
  return x;
}
''', "definite null dereference of 'p'"),
]


def run_case(binary, name, reject, text, diagnostic):
    with tempfile.TemporaryDirectory(prefix="cplus_issue_244_") as td:
        path = os.path.join(td, name + ".c")
        with open(path, "w") as handle:
            handle.write(text.strip())
        result = subprocess.run(
            [binary, "-fsyntax-only", "--sanitize=none", path],
            capture_output=True, check=False, timeout=60)
    output = (result.stdout + result.stderr).decode(errors="replace")
    ok = result.returncode != 0 if reject else result.returncode == 0
    if reject and diagnostic:
        ok = ok and diagnostic in output
    return ok, f"rc={result.returncode} output={output[:500]!r}"


def main():
    selected = [arg for arg in sys.argv[1:]]
    if not os.path.exists(BIN):
        print(f"missing c+ binary at {BIN}", file=sys.stderr)
        return 2
    global PASS, FAIL
    for name, reject, text, diagnostic in CASES:
        if selected and name not in selected:
            continue
        ok, detail = run_case(BIN, name, reject, text, diagnostic)
        if ok:
            PASS += 1
            print(f"  ok   {name}")
        else:
            FAIL += 1
            print(f"  FAIL {name}: {detail}")
    print(f"\nSummary: {PASS} passed, {FAIL} failed")
    return 1 if FAIL else 0


if __name__ == "__main__":
    sys.exit(main())
