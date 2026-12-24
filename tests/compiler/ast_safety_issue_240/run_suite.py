#!/usr/bin/env python3
"""Deterministic regressions for AstSafetyCheck issue #240.

A release inside if/for/while/do/switch must still be recorded, so a later
dereference or second free in the same construct is rejected. All cases are
check-only: no build, no run, no network.

Usage:
    CPLUS_BIN=/path/to/c+ python3 tests/compiler/ast_safety_issue_240/run_suite.py
    CPLUS_BIN=/path/to/c+ python3 tests/compiler/ast_safety_issue_240/run_suite.py issue240_neg_for_uaf
"""
import os
import subprocess
import sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", "..", ".."))
BIN = os.environ.get("CPLUS_BIN", os.path.join(ROOT, "build-alpha", "c+"))
HERE = os.path.dirname(os.path.abspath(__file__))
CASES_DIR = os.path.join(HERE, "cases")

UAF = "[CPLUS-LIFETIME] [CPLUS-SAFE-LIFETIME] use-after-free: dereference of released pointer 'p'"
DOUBLE = "[CPLUS-OWNER] double free of 'p'"
FIELD_DOUBLE = "[CPLUS-OWNER] double free of 's.p'"

# (case file, must_reject, required output fragments)
CASES = [
    ("issue240_neg_if_double_free.c", True, [UAF, DOUBLE]),
    ("issue240_neg_if_field_double_free.c", True, [FIELD_DOUBLE]),
    ("issue240_neg_for_uaf.c", True, [UAF]),
    ("issue240_neg_while_double_free.c", True, [DOUBLE]),
    ("issue240_neg_do_uaf.c", True, [UAF]),
    ("issue240_neg_switch_uaf.c", True, [UAF]),
    ("issue240_neg_else_double_free.c", True, [DOUBLE]),
    ("issue240_pos_free_one_arm.c", False, []),
    ("issue240_pos_early_return.c", False, []),
    ("issue240_pos_both_arms_free.c", False, []),
]


def run_case(name, reject, fragments):
    path = os.path.join(CASES_DIR, name)
    result = subprocess.run(
        [BIN, "-fsyntax-only", "--strict", "--sanitize=none", path],
        capture_output=True, check=False, timeout=60)
    output = (result.stdout + result.stderr).decode(errors="replace")
    ok = result.returncode != 0 if reject else result.returncode == 0
    if any(fragment not in output for fragment in fragments):
        ok = False
    return ok, "rc=%d output=%r" % (result.returncode, output[:600])


def main():
    if not os.path.exists(BIN):
        print("missing c+ binary at " + BIN, file=sys.stderr)
        return 2
    selected = sys.argv[1:]
    cases = [case for case in CASES if not selected or
             case[0] in selected or case[0][:-2] in selected]
    if not cases:
        print("unknown case(s): " + ", ".join(selected), file=sys.stderr)
        return 2
    passed = failed = 0
    for name, reject, fragments in cases:
        ok, detail = run_case(name, reject, fragments)
        if ok:
            passed += 1
            print("ok   " + name)
        else:
            failed += 1
            print("FAIL %s: %s" % (name, detail))
    print("\nast_safety_issue_240: %d cases, %d passed, %d failed" %
          (len(cases), passed, failed))
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
