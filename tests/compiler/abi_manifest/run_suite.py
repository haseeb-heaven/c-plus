#!/usr/bin/env python3
"""Cross-TU interface manifest and ABI mismatch detection suite (#385).

Emits `<object>.cplus-interface` for `-c` builds, then builds dependent TUs
against the object only and checks that incompatible declarations are rejected
with a `[CPLUS-ABI]` diagnostic naming both sides. Matching declarations and
header-shared declarations must keep building and running. A legacy object
without a manifest is UNKNOWN and rejected in STRICT unless trusted.

Run: CPLUS_BIN=$PWD/build/c+ python3 tests/compiler/abi_manifest/run_suite.py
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

    lib_src = (
        "#include <stddef.h>\n"
        "int shared_value(void) { return 7; }\n"
        "void take_int(int x) { (void)x; }\n"
        "int non_variadic(int a) { return a + 1; }\n"
        "struct S { int a; };\n"
        "int use_struct(struct S s) { return s.a; }\n"
    )
    lib = os.path.join(CASE_DIR, "lib.cp")
    with open(lib, "w") as f:
        f.write(lib_src)
    obj = os.path.join(CASE_DIR, "lib.o")
    rc, out, err = run([BIN, "build", "-c", lib, "-o", obj])
    record("interface_manifest_emitted",
           rc == 0 and os.path.exists(obj + ".cplus-interface"),
           f"rc={rc} manifest_exists={os.path.exists(obj + '.cplus-interface')}")

    # Separately compiled consumer with a mismatched return type.
    cases = [
        (
            "function_return_type_mismatch",
            "double shared_value(void);\n"
            "int main(void) { return shared_value() != 0; }\n",
            "shared_value",
        ),
        (
            "parameter_type_mismatch",
            "void take_int(double x);\n"
            "int main(void) { take_int(1.0); return 0; }\n",
            "take_int",
        ),
        (
            "arity_mismatch",
            "void take_int(int x, int y);\n"
            "int main(void) { take_int(1, 2); return 0; }\n",
            "take_int",
        ),
        (
            "variadic_mismatch",
            "int non_variadic(int a, ...);\n"
            "int main(void) { return non_variadic(1); }\n",
            "non_variadic",
        ),
        (
            "struct_layout_mismatch",
            "struct S { int a; int b; };\n"
            "int use_struct(struct S s);\n"
            "int main(void) { struct S s = {1, 2}; return use_struct(s); }\n",
            "use_struct",
        ),
    ]
    for name, src, sym in cases:
        path = os.path.join(CASE_DIR, name + ".cp")
        with open(path, "w") as f:
            f.write(src)
        rc, out, err = run([BIN, "build", path, obj, "-o",
                            os.path.join(CASE_DIR, name + ".bin")])
        combined = (out + err).strip()
        record(name,
               rc != 0 and "CPLUS-ABI" in combined and sym in combined,
               f"rc={rc} diag={combined.splitlines()[:2]}")

    # Header-shared matching declarations: no false positive, and it runs.
    header = os.path.join(CASE_DIR, "api.h")
    with open(header, "w") as f:
        f.write("struct S { int a; };\n"
                "int shared_value(void);\n"
                "void take_int(int x);\n"
                "int non_variadic(int a);\n"
                "int use_struct(struct S s);\n")
    hdr_main = os.path.join(CASE_DIR, "header_main.cp")
    with open(hdr_main, "w") as f:
        f.write("#include <stdio.h>\n#include \"api.h\"\n"
                "int main(void) { struct S s = {5}; "
                "printf(\"%d %d\\n\", shared_value(), use_struct(s)); "
                "take_int(1); return non_variadic(0) == 1 ? 0 : 1; }\n")
    exe = os.path.join(CASE_DIR, "header_main.bin")
    rc, out, err = run([BIN, "build", hdr_main, obj, "-o", exe])
    if rc == 0:
        rc2, o2, e2 = run([exe])
        record("header_shared_declarations_ok",
               rc2 == 0 and "7 5" in o2,
               f"build rc=0 run rc={rc2} out={o2.strip()!r}")
    else:
        record("header_shared_declarations_ok", False,
               f"build rc={rc} {err.strip()[:200]}")

    # Legacy object without a manifest: UNKNOWN in STRICT unless trusted.
    legacy_obj = os.path.join(CASE_DIR, "legacy_stub.o")
    with open(legacy_obj, "wb") as f:
        f.write(b"")
    plain = os.path.join(CASE_DIR, "plain_main.cp")
    with open(plain, "w") as f:
        f.write("int main(void) { return 0; }\n")
    # Non-STRICT reports the missing manifest as UNKNOWN (never implicit PASS).
    rc, out, err = run([BIN, "check", plain, legacy_obj])
    combined = (out + err).strip()
    record("missing_manifest_unknown_note",
           rc == 0 and "UNKNOWN" in combined and "manifest" in combined,
           f"rc={rc} diag={combined.splitlines()[:2]}")
    # STRICT fails closed on a legacy object: either the strict argument gate
    # rejects the object or the manifest gate rejects it; never a silent pass.
    rc, out, err = run([BIN, "check", "--strict", plain, legacy_obj])
    combined = (out + err).strip()
    record("missing_manifest_strict_fails_closed",
           rc != 0 and ("manifest" in combined or "allow-list" in combined),
           f"rc={rc} diag={combined.splitlines()[:2]}")
    env = dict(os.environ, CPLUS_TRUSTED_ABI_OBJECTS=legacy_obj)
    rc, out, err = run([BIN, "check", plain, legacy_obj], env=env)
    combined = (out + err).strip()
    record("missing_manifest_trusted_object_ok",
           rc == 0 and "UNKNOWN: object" not in combined,
           f"rc={rc} out={combined[:160]}")

    passed = sum(1 for r in records if r["passed"])
    failed = len(records) - passed
    with open(os.path.join(OUT, "summary.json"), "w") as f:
        json.dump({"platform": platform.platform(), "passed": passed,
                   "failed": failed, "records": records}, f, indent=2)
    print(f"\n{passed} passed / {failed} failed")
    return 0 if failed == 0 else 1


if __name__ == "__main__":
    sys.exit(main())
