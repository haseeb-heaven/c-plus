#!/usr/bin/env python3
"""Pointer aliasing and provenance regression suite (#377).

Every unsafe case must be rejected by `c+ -fsyntax-only` with a provenance diagnostic;
every safe case must be accepted and, where marked, build and run. Cases cover
alias invalidation on release, integer round-trips carrying provenance,
stale writes, double release through an alias, invalid reassignment of an
owned pointer, release of a stack address, local-address escape, and the
UNKNOWN-provenance Note for an external function.

Run: CPLUS_BIN=$PWD/build/c+ python3 tests/compiler/provenance/run_suite.py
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

STD = "#include <stdlib.h>\n#include <stdint.h>\n"


def run(cmd, timeout=90):
    p = subprocess.run(
        cmd, stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True,
        timeout=timeout,
    )
    return p.returncode, p.stdout, p.stderr


UNSAFE = [
    (
        "alias_invalidated_by_release",
        STD + "int main(void) { int *p = malloc(sizeof(int)); int *q = p; "
              "*q = 1; free(p); return *q; }\n",
        "stale pointer",
    ),
    (
        "integer_roundtrip_stale",
        STD + "int main(void) { int *p = malloc(sizeof(int)); "
              "uintptr_t u = (uintptr_t)p; int *q = (int *)u; free(p); "
              "return *q; }\n",
        "stale pointer",
    ),
    (
        "write_through_stale_alias",
        STD + "int main(void) { int *p = malloc(sizeof(int)); int *q = p; "
              "free(q); *p = 5; return 0; }\n",
        "stale pointer",
    ),
    (
        "double_release_through_alias",
        STD + "int main(void) { int *p = malloc(sizeof(int)); int *q = p; "
              "free(p); free(q); return 0; }\n",
        "double release",
    ),
    (
        "invalid_reassignment_owned",
        STD + "int main(void) { int *p = malloc(sizeof(int)); "
              "p = malloc(sizeof(int)); free(p); return 0; }\n",
        "invalid reassignment",
    ),
    (
        "release_of_stack_address",
        STD + "int main(void) { int x = 1; int *p = &x; free(p); return 0; }\n",
        "release of non-heap pointer",
    ),
    (
        "local_address_escape",
        STD + "int *leak_addr(void) { int x = 1; return &x; }\n"
              "int main(void) { return leak_addr() != 0; }\n",
        "local-address escape",
    ),
]

SAFE = [
    (
        "cast_roundtrip_valid_use",
        STD + "int main(void) { int *p = malloc(sizeof(int)); "
              "uintptr_t u = (uintptr_t)p; int *q = (int *)u; *q = 3; "
              "free(p); return 0; }\n",
        "CAST_OK",
    ),
    (
        "reassign_after_release",
        STD + "int main(void) { int *p = malloc(sizeof(int)); *p = 1; "
              "free(p); p = malloc(sizeof(int)); *p = 2; free(p); "
              "return 0; }\n",
        "REASSIGN_OK",
    ),
    (
        "pointer_arithmetic_alias",
        STD + "int main(void) { int *p = malloc(4 * sizeof(int)); "
              "int *q = p + 1; *q = 2; free(p); return 0; }\n",
        "ARITH_OK",
    ),
]


def main():
    os.makedirs(CASE_DIR, exist_ok=True)
    records = []

    def record(name, ok, detail):
        records.append({"name": name, "passed": ok, "detail": detail})
        print(("PASS " if ok else "FAIL ") + name + ": " + detail)

    for name, src, want in UNSAFE:
        path = os.path.join(CASE_DIR, name + ".c")
        with open(path, "w") as f:
            f.write(src)
        rc, out, err = run([BIN, "-fsyntax-only", path])
        combined = (out + err).strip()
        record(
            name,
            rc != 0 and want in combined,
            f"rc={rc} want={want!r} found={want in combined} "
            f"diag={combined.splitlines()[:2]}",
        )

    for name, src, marker in SAFE:
        path = os.path.join(CASE_DIR, name + ".c")
        with open(path, "w") as f:
            f.write(src)
        rc, out, err = run([BIN, "-fsyntax-only", path])
        combined = (out + err).strip()
        record(name, rc == 0, f"rc={rc} output={combined[:160]}")
        if rc == 0:
            exe = os.path.join(CASE_DIR, name + ".bin")
            rc2, o2, e2 = run([BIN, path, "-o", exe])
            if rc2 != 0:
                record(name + "_build", False, f"rc={rc2} {e2.strip()[:160]}")
            else:
                rc3, o3, e3 = run([exe])
                record(name + "_run", rc3 == 0, f"exit={rc3}")

    unknown_src = (
        STD + "void *get_ext(void);\n"
              "int main(void) { int *p = (int *)get_ext(); return p != 0; }\n"
    )
    upath = os.path.join(CASE_DIR, "unknown_external_pointer.c")
    with open(upath, "w") as f:
        f.write(unknown_src)
    rc, out, err = run([BIN, "-fsyntax-only", upath])
    combined = (out + err).strip()
    record(
        "unknown_external_provenance_note",
        "provenance UNKNOWN" in combined,
        f"rc={rc} note={'provenance UNKNOWN' in combined} "
        f"output={combined.splitlines()[:2]}",
    )

    passed = sum(1 for r in records if r["passed"])
    failed = len(records) - passed
    with open(os.path.join(OUT, "summary.json"), "w") as f:
        json.dump(
            {
                "platform": platform.platform(),
                "passed": passed,
                "failed": failed,
                "records": records,
            },
            f,
            indent=2,
        )
    print(f"\n{passed} passed / {failed} failed")
    return 0 if failed == 0 else 1


if __name__ == "__main__":
    sys.exit(main())
