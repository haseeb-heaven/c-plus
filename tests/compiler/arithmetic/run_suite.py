#!/usr/bin/env python3
"""Runtime checked arithmetic regression suite (#381).

Builds each program with `--default --no-werror --sanitize=none` so a runtime
value (derived from argv) cannot be rejected statically and the runtime guard
is what must fire. A guarded failure exits with a non-zero status and prints
`C+ runtime error`.

Run: CPLUS_BIN=$PWD/build/c+ python3 tests/compiler/arithmetic/run_suite.py
"""
import json
import os
import platform
import subprocess
import sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", "..", ".."))
BIN = os.environ.get("CPLUS_BIN", os.path.join(ROOT, "build", "c+"))
HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(HERE, "results")
CASE_DIR = os.path.join(OUT, "cases")

PRE = "#include <stdio.h>\n#include <stdlib.h>\n#include <stdint.h>\n#include <limits.h>\n#include <stddef.h>\n"

TRAP_CASES = [
    (
        "signed_add_32",
        "int main(int argc, char **argv) { (void)argv; int a = argc > 1 ? INT_MAX : 1; int b = argc; int c = a + b; printf(\"%d\\n\", c); return 0; }\n",
        "signed integer overflow",
    ),
    (
        "signed_sub_32",
        "int main(int argc, char **argv) { (void)argv; int a = argc > 1 ? INT_MIN : 1; int b = argc; int c = a - b; printf(\"%d\\n\", c); return 0; }\n",
        "signed integer overflow",
    ),
    (
        "signed_mul_64",
        "int main(int argc, char **argv) { (void)argv; long long a = argc > 1 ? LLONG_MAX : 1; int b = argc; long long c = a * b; printf(\"%lld\\n\", c); return 0; }\n",
        "signed integer overflow",
    ),
    (
        "signed_mul_32",
        "int main(int argc, char **argv) { (void)argv; int a = argc > 1 ? 100000 : 1; int b = argc > 1 ? 100000 : 1; int c = a * b; printf(\"%d\\n\", c); return 0; }\n",
        "signed integer overflow",
    ),
    (
        "compound_add_assign",
        "int main(int argc, char **argv) { (void)argv; int a = argc > 1 ? INT_MAX : 1; a += argc; printf(\"%d\\n\", a); return 0; }\n",
        "signed integer overflow",
    ),
    (
        "compound_mul_assign",
        "int main(int argc, char **argv) { (void)argv; int a = argc > 1 ? 100000 : 1; a *= (argc + 100000); printf(\"%d\\n\", a); return 0; }\n",
        "signed integer overflow",
    ),
    (
        "increment_overflow",
        "int main(int argc, char **argv) { (void)argv; int a = argc > 1 ? INT_MAX : 1; a++; printf(\"%d\\n\", a); return 0; }\n",
        "signed integer overflow",
    ),
    (
        "decrement_underflow",
        "int main(int argc, char **argv) { (void)argv; int a = argc > 1 ? INT_MIN : 1; a--; printf(\"%d\\n\", a); return 0; }\n",
        "signed integer overflow",
    ),
    (
        "nested_expression",
        "int main(int argc, char **argv) { (void)argv; int a = argc > 1 ? 100000 : 1; int b = argc + 1; int c = (a + b) * (a - b); printf(\"%d\\n\", c); return 0; }\n",
        "signed integer overflow",
    ),
    (
        "division_by_zero_signed",
        "int main(int argc, char **argv) { (void)argv; int z = argc > 1 ? 0 : 1; printf(\"%d\\n\", 10 / z); return 0; }\n",
        "division by zero",
    ),
    (
        "remainder_by_zero",
        "int main(int argc, char **argv) { (void)argv; int z = argc > 1 ? 0 : 1; printf(\"%d\\n\", 10 % z); return 0; }\n",
        "division by zero",
    ),
    (
        "division_by_zero_unsigned",
        "int main(int argc, char **argv) { (void)argv; unsigned z = argc > 1 ? 0u : 1u; printf(\"%u\\n\", 10u / z); return 0; }\n",
        "division by zero",
    ),
    (
        "signed_min_div_minus_one",
        "int main(int argc, char **argv) { (void)argv; int x = argc > 1 ? INT_MIN : 1; int d = argc > 1 ? -1 : 1; printf(\"%d\\n\", x / d); return 0; }\n",
        "signed integer overflow",
    ),
    (
        "signed_min_rem_minus_one",
        "int main(int argc, char **argv) { (void)argv; int x = argc > 1 ? INT_MIN : 1; int d = argc > 1 ? -1 : 1; printf(\"%d\\n\", x % d); return 0; }\n",
        "signed integer overflow",
    ),
    (
        "invalid_shift_count",
        "int main(int argc, char **argv) { (void)argv; int s = argc + 31; printf(\"%d\\n\", 1 << s); return 0; }\n",
        "invalid shift",
    ),
    (
        "negative_shift_count",
        "int main(int argc, char **argv) { (void)argv; int s = argc - 3; printf(\"%d\\n\", 1 << s); return 0; }\n",
        "invalid shift",
    ),
    (
        "signed_left_shift_overflow",
        "int main(int argc, char **argv) { (void)argv; int x = argc > 1 ? 100000 : 1; int r = x << (argc + 19); printf(\"%d\\n\", r); return 0; }\n",
        "left shift",
    ),
    (
        "narrowing_conversion_runtime",
        "int main(int argc, char **argv) { (void)argv; long long x = (long long)argc * 5000000000LL; int y = (int)x; printf(\"%d\\n\", y); return 0; }\n",
        "conversion",
    ),
    (
        "allocation_size_mul_overflow",
        "int main(int argc, char **argv) { (void)argv; void *p = malloc((size_t)argc * 0x8000000000000000ull); printf(\"%p\\n\", p); free(p); return 0; }\n",
        "allocation size overflow",
    ),
    (
        "allocation_size_add_overflow",
        "int main(int argc, char **argv) { (void)argv; void *p = malloc((size_t)argc + SIZE_MAX); printf(\"%p\\n\", p); free(p); return 0; }\n",
        "allocation size overflow",
    ),
]

POSITIVE = [
    (
        "add_mul_ok",
        "int main(int argc, char **argv) { (void)argv; int a = argc + 1; int b = argc + 2; printf(\"%d\\n\", (a + b) * (a - b)); return 0; }\n",
        "-7",
    ),
    (
        "compound_ok",
        "int main(int argc, char **argv) { (void)argv; int a = argc; a += 2; a *= 3; a--; printf(\"%d\\n\", a); return 0; }\n",
        "11",
    ),
    (
        "unsigned_wrap_is_defined_c_behavior",
        "int main(int argc, char **argv) { (void)argv; unsigned x = argc > 1 ? 4294967295u : 0u; unsigned y = x + 1u; printf(\"%u\\n\", y); return 0; }\n",
        "0",
    ),
]


def run(cmd, timeout=90):
    p = subprocess.run(cmd, stdout=subprocess.PIPE, stderr=subprocess.PIPE,
                       text=True, timeout=timeout)
    return p.returncode, p.stdout, p.stderr


def main():
    os.makedirs(CASE_DIR, exist_ok=True)
    records = []

    def record(name, ok, detail):
        records.append({"name": name, "passed": ok, "detail": detail})
        print(("PASS " if ok else "FAIL ") + name + ": " + detail)

    for name, src, want in TRAP_CASES:
        path = os.path.join(CASE_DIR, name + ".c")
        with open(path, "w") as f:
            f.write(PRE + src)
        exe = os.path.join(CASE_DIR, name + ".bin")
        rc, out, err = run([BIN, "build", "--default", "--no-werror",
                            "--sanitize=none", path, "-o", exe])
        if rc != 0:
            record(name, False, f"build rc={rc} out={err.strip()[:160]}")
            continue
        rc2, o2, e2 = run([exe, "arg"])
        combined = (o2 + e2).strip()
        record(
            name,
            rc2 != 0 and "C+ runtime error" in combined and want in combined,
            f"run rc={rc2} want={want!r} found={want in combined} "
            f"msg={combined.splitlines()[-1:]}",
        )

    for name, src, want in POSITIVE:
        path = os.path.join(CASE_DIR, name + ".c")
        with open(path, "w") as f:
            f.write(PRE + src)
        exe = os.path.join(CASE_DIR, name + ".bin")
        rc, out, err = run([BIN, "build", "--default", "--no-werror",
                            "--sanitize=none", path, "-o", exe])
        if rc != 0:
            record(name, False, f"build rc={rc} {err.strip()[:160]}")
            continue
        rc2, o2, e2 = run([exe, "arg"])
        record(name, rc2 == 0 and o2.strip() == want,
               f"exit={rc2} out={o2.strip()!r} want={want!r}")

    # Legacy C mode must keep plain C behavior: no C+ instrumentation.
    legacy_src = (
        "int main(int argc, char **argv) { (void)argv; int a = argc > 1 ? INT_MAX : 1; "
        "int c = a + argc; printf(\"%d\\n\", c); return 0; }\n"
    )
    legacy = os.path.join(CASE_DIR, "legacy_no_guard.c")
    with open(legacy, "w") as f:
        f.write(PRE + legacy_src)
    legacy_bin = os.path.join(CASE_DIR, "legacy_no_guard.bin")
    rc, out, err = run([BIN, "build", "--legacy-c", "--sanitize=none",
                        legacy, "-o", legacy_bin])
    if rc == 0:
        rc2, o2, e2 = run([legacy_bin, "arg"])
        record("legacy_c_no_instrumentation",
               "C+ runtime error" not in (o2 + e2),
               f"legacy run rc={rc2} out={(o2 + e2).strip()[:80]}")
    else:
        record("legacy_c_no_instrumentation", False,
               f"legacy build rc={rc} {err.strip()[:160]}")

    passed = sum(1 for r in records if r["passed"])
    failed = len(records) - passed
    with open(os.path.join(OUT, "summary.json"), "w") as f:
        json.dump({"platform": platform.platform(), "passed": passed,
                   "failed": failed, "records": records}, f, indent=2)
    print(f"\n{passed} passed / {failed} failed")
    return 0 if failed == 0 else 1


if __name__ == "__main__":
    sys.exit(main())
