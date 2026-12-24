#!/usr/bin/env python3
"""Raw-C string and object-extent safety regression suite (#382).

Covers missing NUL terminators, flexible-array member copies, declared struct
size versus dynamically allocated extent, and signed/unsigned comparison
hazards, plus positive controls.

Run: CPLUS_BIN=$PWD/build/c+ python3 tests/compiler/raw_extent/run_suite.py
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

PRE = "#include <stdio.h>\n#include <stdlib.h>\n#include <string.h>\n#include <stdint.h>\n\n"

UNSAFE = [
    (
        "strncpy_no_terminator_fixed",
        "int main(void) { char word[5]; strncpy(word, \"Hello\", 5); "
        "printf(\"%s\\n\", word); return 0; }\n",
        "does not NUL-terminate",
    ),
    (
        "strncpy_no_terminator_heap",
        "int main(void) { char *buf = malloc(5); strncpy(buf, \"Hello\", 5); "
        "printf(\"%s\\n\", buf); free(buf); return 0; }\n",
        "does not NUL-terminate",
    ),
    (
        "flexible_array_copy_exceeds_tail",
        "struct Packet { int length; char payload[]; };\n"
        "int main(void) { struct Packet *p = malloc(sizeof(struct Packet)); "
        "p->length = 4; memcpy(p->payload, \"DATA\", 4); free(p); return 0; }\n",
        "exceeds flexible-array member",
    ),
    (
        "flexible_array_struct_assignment",
        "struct Packet { int length; char payload[]; };\n"
        "int main(void) { struct Packet *p1 = malloc(sizeof(struct Packet) + 4); "
        "struct Packet *p2 = malloc(sizeof(struct Packet)); *p2 = *p1; "
        "free(p1); free(p2); return 0; }\n",
        "flexible-array member",
    ),
    (
        "signed_unsigned_comparison_negative",
        "int main(void) { int index = -1; size_t length = 10; "
        "if (index < length) printf(\"in\\n\"); return 0; }\n",
        "signed/unsigned comparison",
    ),
]

SAFE = [
    (
        "strncpy_padded_ok",
        "#include <stdio.h>\n#include <string.h>\n"
        "int main(void) { char word[6]; strncpy(word, \"Hi\", 6); "
        "printf(\"%s\\n\", word); return 0; }\n",
        "Hi",
    ),
    (
        "strncpy_with_explicit_terminator_ok",
        "#include <stdio.h>\n#include <string.h>\n"
        "int main(void) { char word[5]; strncpy(word, \"Hello\", 4); "
        "word[4] = '\\0'; printf(\"%s\\n\", word); return 0; }\n",
        "Hell",
    ),
    (
        "flexible_array_copy_within_allocation_ok",
        PRE + "struct Packet { int length; char payload[]; };\n"
        "int main(void) { struct Packet *p = malloc(sizeof(struct Packet) + 4); "
        "p->length = 4; memcpy(p->payload, \"DATA\", 4); free(p); return 0; }\n",
        "",
    ),
    (
        "signed_unsigned_comparison_nonnegative_ok",
        PRE + "int main(void) { int index = 1; size_t length = 10; "
        "if (index < length) printf(\"ok\\n\"); return 0; }\n",
        "ok",
    ),
]


def run(cmd, timeout=90, env=None):
    p = subprocess.run(cmd, stdout=subprocess.PIPE, stderr=subprocess.PIPE,
                       text=True, timeout=timeout, env=env)
    return p.returncode, p.stdout, p.stderr


def main():
    os.makedirs(CASE_DIR, exist_ok=True)
    records = []

    def record(name, ok, detail):
        records.append({"name": name, "passed": ok, "detail": detail})
        print(("PASS " if ok else "FAIL ") + name + ": " + detail)

    for name, src, want in UNSAFE:
        path = os.path.join(CASE_DIR, name + ".c")
        with open(path, "w") as f:
            f.write(PRE + src)
        rc, out, err = run([BIN, "-fsyntax-only", "--strict", "--sanitize=none", path])
        combined = (out + err).strip()
        record(name, rc != 0 and want in combined,
               f"rc={rc} want={want!r} found={want in combined} "
               f"diag={combined.splitlines()[:2]}")

    for name, src, marker in SAFE:
        path = os.path.join(CASE_DIR, name + ".c")
        with open(path, "w") as f:
            f.write(src)
        rc, out, err = run([BIN, "-fsyntax-only", "--strict", "--sanitize=none", path])
        combined = (out + err).strip()
        record(name, rc == 0, f"rc={rc} output={combined[:180]}")
        if rc == 0 and marker:
            exe = os.path.join(CASE_DIR, name + ".bin")
            rc2, o2, e2 = run([BIN, "--strict", "--sanitize=none",
                               path, "-o", exe])
            if rc2 != 0:
                record(name + "_run", False, f"build rc={rc2} {e2.strip()[:120]}")
            else:
                rc3, o3, e3 = run([exe])
                record(name + "_run", rc3 == 0 and o3.strip() == marker,
                       f"exit={rc3} out={o3.strip()!r}")

    # Flexible-array destination whose dynamic extent is UNKNOWN: STRICT
    # must reject rather than assume the declared struct extent is safe.
    unknown_src = (
        "struct Packet { int length; char payload[]; };\n"
        "void copy(struct Packet *p) { memcpy(p->payload, \"AB\", 2); }\n"
        "int main(void) { return 0; }\n"
    )
    upath = os.path.join(CASE_DIR, "flexible_array_unknown_extent.c")
    with open(upath, "w") as f:
        f.write(PRE + unknown_src)
    rc, out, err = run([BIN, "-fsyntax-only", "--strict", "--sanitize=none", upath])
    combined = (out + err).strip()
    record(
        "flexible_array_unknown_extent_strict",
        rc != 0 and "UNKNOWN" in combined,
        f"rc={rc} output={combined.splitlines()[:2]}",
    )

    passed = sum(1 for r in records if r["passed"])
    failed = len(records) - passed
    with open(os.path.join(OUT, "summary.json"), "w") as f:
        json.dump({"platform": platform.platform(), "passed": passed,
                   "failed": failed, "records": records}, f, indent=2)
    print(f"\n{passed} passed / {failed} failed")
    return 0 if failed == 0 else 1


if __name__ == "__main__":
    sys.exit(main())
