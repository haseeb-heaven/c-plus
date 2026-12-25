#!/usr/bin/env python3
"""Deterministic semantic fuzzer for C+ safety and type-level passes (issue #409).

This harness extends the bounded fuzzing foundation from issue #292 to the
semantic paths the in-process dependency-free harness cannot reach:

  * ast-safety       AstSafetyCheck / ownership analysis (via the c+ driver)
  * raii-ownership   resource scope cleanup, explicit drop, move/borrow
  * nullability      NonNullCheck (raw pointer null obligations)
  * static-bounds    StaticBoundsCheck (constant/negative/loop bounds)
  * exceptions       try/catch/throw lowering plus cleanup-bypass negatives
  * cross-tu         ownership summary sidecars and interface manifests
  * types            C+ type rules: resource destructor, constant conversions,
                     overflow and division-by-zero front-end rejection
  * templates        template structs, classes, functions and drop members:
                     monomorphised instantiations and rejected invalid usage
  * optimizer        the same well-defined program built with --debug (-O0)
                     and --release (-O2) must agree on stdout and exit status
  * concurrency      data-race analysis: unsynchronised shared writes, held
                     locks, lock-order inversions and accepted synchronised
                     programs

Every generated case has a *sound* oracle, chosen so undefined C behaviour is
never used as a differential oracle:

  * ``accept`` - a program constructed to be well-formed and free of C+
    safety violations must be accepted.  A rejection is a false positive.
  * ``reject`` - a program containing a definite, documented violation must
    be rejected with the named diagnostic.  Acceptance is a safety bypass.
  * ``build_run`` - a well-defined program must build, run and produce the
    exact expected stdout.
  * cross-TU cases compile a library object (and its sidecar) first and then
    check a consumer against the object, never against a source re-parse.

Determinism: every case is a pure function of ``--seed``, the subsystem and
the case index.  Each check action runs twice and the diagnostic signature
must be byte-identical.  A failure is minimized by line deletion, saved under
``results/failures/<subsystem>/...`` with its seed and a replay command, and
exits non-zero when --strict (or FUZZ_STRICT=1) is set.

The retained regression corpus lives in ``semantic_corpus/`` as JSON manifests
and is replayed by ``--replay-corpus``; it is also run by the CI gate.
"""
import argparse
import concurrent.futures
import json
import os
import pathlib
import random
import shutil
import subprocess
import sys
import time

ROOT = pathlib.Path(__file__).resolve().parents[3]
HERE = pathlib.Path(__file__).resolve().parent

SUBSYSTEMS = [
    "ast-safety",
    "raii-ownership",
    "nullability",
    "static-bounds",
    "exceptions",
    "cross-tu",
    "types",
    "templates",
    "optimizer",
    "concurrency",
]

CHECK_FLAGS = ["-fsyntax-only", "--strict", "--sanitize=none",
               "--diagnostics-format=json"]


# ---------------------------------------------------------------------------
# Generators.  Each returns one case dict; the category cycles deterministically
# with the case index so every bounded run covers each oracle direction.
# ---------------------------------------------------------------------------
def ident(rng, prefix):
    return "%s_%x" % (prefix, rng.randrange(0x1000, 0xFFFF))


def make_case(subsystem, index, seed):
    rng = random.Random(seed)
    if subsystem == "ast-safety":
        return gen_ast_safety(rng, index, seed)
    if subsystem == "raii-ownership":
        return gen_raii(rng, index, seed)
    if subsystem == "nullability":
        return gen_nullability(rng, index, seed)
    if subsystem == "static-bounds":
        return gen_bounds(rng, index, seed)
    if subsystem == "exceptions":
        return gen_exceptions(rng, index, seed)
    if subsystem == "cross-tu":
        return gen_cross_tu(rng, index, seed)
    if subsystem == "types":
        return gen_types(rng, index, seed)
    if subsystem == "templates":
        return gen_templates(rng, index, seed)
    if subsystem == "optimizer":
        return gen_optimizer(rng, index, seed)
    if subsystem == "concurrency":
        return gen_concurrency(rng, index, seed)
    raise ValueError("unknown subsystem: " + subsystem)


def base_case(subsystem, index, seed, files, actions, note=""):
    return {
        "name": "%s-%03d-%08x" % (subsystem, index, seed),
        "subsystem": subsystem,
        "seed": seed,
        "files": files,
        "actions": actions,
        "note": note,
    }


def gen_ast_safety(rng, index, seed):
    cats = ["uaf", "double-free", "invalid-free", "heap-oob", "heap-ok",
            "free-ok", "alias-double-free"]
    cat = cats[index % len(cats)]
    p = ident(rng, "p")
    val = rng.randrange(1, 99)
    if cat == "uaf":
        src = (
            "#include <stdlib.h>\n"
            "int main(void) {\n"
            "  int *%s = (int *)malloc(sizeof(int));\n"
            "  if (!%s) return 1;\n"
            "  *%s = %d;\n"
            "  free(%s);\n"
            "  return *%s;\n"
            "}\n" % (p, p, p, val, p, p))
        act = {"op": "check", "args": CHECK_FLAGS + ["main.cp"],
               "expect": "reject", "contains": ["use-after-free"]}
    elif cat == "double-free":
        src = (
            "#include <stdlib.h>\n"
            "int main(void) {\n"
            "  int *%s = (int *)malloc(sizeof(int));\n"
            "  if (!%s) return 1;\n"
            "  *%s = %d;\n"
            "  free(%s);\n"
            "  free(%s);\n"
            "  return 0;\n"
            "}\n" % (p, p, p, val, p, p))
        act = {"op": "check", "args": CHECK_FLAGS + ["main.cp"],
               "expect": "reject", "contains": ["double free"]}
    elif cat == "invalid-free":
        x = ident(rng, "x")
        src = (
            "#include <stdlib.h>\n"
            "int main(void) {\n"
            "  int %s = %d;\n"
            "  free(&%s);\n"
            "  return 0;\n"
            "}\n" % (x, val, x))
        act = {"op": "check", "args": CHECK_FLAGS + ["main.cp"],
               "expect": "reject", "contains": ["invalid free"]}
    elif cat == "heap-oob":
        k = 1 + (rng.randrange(0, 3))
        src = (
            "#include <stdlib.h>\n"
            "int main(void) {\n"
            "  int *%s = (int *)malloc(sizeof(int));\n"
            "  if (!%s) return 1;\n"
            "  %s[%d] = %d;\n"
            "  free(%s);\n"
            "  return 0;\n"
            "}\n" % (p, p, p, k, val, p))
        act = {"op": "check", "args": CHECK_FLAGS + ["main.cp"],
               "expect": "reject", "contains": ["exceeds heap allocation"]}
    elif cat == "heap-ok":
        src = (
            "#include <stdlib.h>\n"
            "int main(void) {\n"
            "  int *%s = (int *)malloc(sizeof(int));\n"
            "  if (!%s) return 1;\n"
            "  %s[0] = %d;\n"
            "  int r = *%s;\n"
            "  free(%s);\n"
            "  return r == %d ? 0 : 1;\n"
            "}\n" % (p, p, p, val, p, p, val))
        act = {"op": "check", "args": CHECK_FLAGS + ["main.cp"],
               "expect": "accept"}
    elif cat == "free-ok":
        src = (
            "#include <stdlib.h>\n"
            "int main(void) {\n"
            "  int *%s = (int *)malloc(sizeof(int));\n"
            "  if (!%s) return 1;\n"
            "  *%s = %d;\n"
            "  free(%s);\n"
            "  return 0;\n"
            "}\n" % (p, p, p, val, p))
        act = {"op": "check", "args": CHECK_FLAGS + ["main.cp"],
               "expect": "accept"}
    else:  # alias-double-free: both names refer to the same allocation
        q = ident(rng, "q")
        src = (
            "#include <stdlib.h>\n"
            "int main(void) {\n"
            "  int *%s = (int *)malloc(sizeof(int));\n"
            "  if (!%s) return 1;\n"
            "  int *%s = %s;\n"
            "  *%s = %d;\n"
            "  free(%s);\n"
            "  free(%s);\n"
            "  return 0;\n"
            "}\n" % (p, p, q, p, p, val, p, q))
        act = {"op": "check", "args": CHECK_FLAGS + ["main.cp"],
               "expect": "reject", "contains": ["double free"]}
    return base_case("ast-safety", index, seed, {"main.cp": src}, [act], cat)


RAII_PRE = (
    '#include <stdio.h>\n'
    '#include "cplus/cplus.h"\n'
    'resource struct %s { int id; };\n'
    'void %s_drop(%s *r) { if (r->id) { printf("D%%d\\n", r->id); r->id = 0; } }\n')


def gen_raii(rng, index, seed):
    cats = ["use-after-drop", "double-drop", "goto-bypass", "throw-bypass",
            "move-after-drop", "positive-scope", "out-param-escape",
            "unknown-release"]
    cat = cats[index % len(cats)]
    r = ident(rng, "R")
    v = rng.randrange(1, 50)
    pre = RAII_PRE % (r, r, r)
    if cat == "use-after-drop":
        src = pre + (
            "int main(void) {\n"
            "  %s a = {%d};\n"
            "  %s_drop(&a);\n"
            "  return a.id;\n"
            "}\n" % (r, v, r))
        act = {"op": "check", "args": CHECK_FLAGS + ["main.cp"],
               "expect": "reject", "contains": ["use-after-destroy"]}
    elif cat == "double-drop":
        src = pre + (
            "int main(void) {\n"
            "  %s a = {%d};\n"
            "  %s_drop(&a);\n"
            "  %s_drop(&a);\n"
            "  return 0;\n"
            "}\n" % (r, v, r, r))
        act = {"op": "check", "args": CHECK_FLAGS + ["main.cp"],
               "expect": "reject",
               "contains": ["explicitly dropped more than once"]}
    elif cat == "goto-bypass":
        src = pre + (
            "int main(void) {\n"
            "  { %s x = {%d}; goto L; }\n"
            "L: return 0;\n"
            "}\n" % (r, v))
        act = {"op": "check", "args": CHECK_FLAGS + ["main.cp"],
               "expect": "reject", "contains": ["bypasses C+ cleanup"]}
    elif cat == "throw-bypass":
        src = pre + (
            "int main(void) {\n"
            '  try { %s a = {%d}; throw "x"; }\n'
            "  catch (Exception e) { (void)e; }\n"
            "  return 0;\n"
            "}\n" % (r, v))
        act = {"op": "check",
               "args": ["-fsyntax-only", "--sanitize=none",
                        "--diagnostics-format=json", "main.cp"],
               "expect": "reject", "contains": ["bypasses C+ cleanup"]}
    elif cat == "move-after-drop":
        src = pre + (
            "int main(void) {\n"
            "  %s a = {%d};\n"
            "  %s_drop(&a);\n"
            "  %s b = cplus_move(a);\n"
            "  (void)b;\n"
            "  return 0;\n"
            "}\n" % (r, v, r, r))
        act = {"op": "check", "args": CHECK_FLAGS + ["main.cp"],
               "expect": "reject",
               "contains": ["move of destroyed resource"]}
    elif cat == "out-param-escape":
        src = (
            "static void give(int **out) {\n"
            "  int local = %d;\n"
            "  *out = &local;\n"
            "}\n"
            "int main(void) {\n"
            "  int slot = 0;\n"
            "  int *p = &slot;\n"
            "  give(&p);\n"
            "  return *p;\n"
            "}\n" % v)
        act = {"op": "check", "args": CHECK_FLAGS + ["main.cp"],
               "expect": "reject",
               "contains": ["address of local escapes through out-parameter"]}
    elif cat == "unknown-release":
        src = (
            '#include "cplus/cplus.h"\n'
            "int main(void) {\n"
            "  int x = %d;\n"
            "  cplus_release(&x);\n"
            "  return x;\n"
            "}\n" % v)
        act = {"op": "check", "args": CHECK_FLAGS + ["main.cp"],
               "expect": "reject", "contains": ["invalid free"]}
    else:  # positive-scope
        src = pre + (
            "int main(void) {\n"
            "  %s a = {%d};\n"
            "  { %s b = {%d}; }\n"
            '  printf("END\\n");\n'
            "  return 0;\n"
            "}\n" % (r, v, r, v + 1))
        expect_out = "D%d\nEND\nD%d\n" % (v + 1, v)
        act = {"op": "build_run",
               "args": ["--default", "--sanitize=none", "main.cp"],
               "expect_stdout": expect_out, "expect_rc": 0}
    return base_case("raii-ownership", index, seed, {"main.cp": src}, [act], cat)


def gen_nullability(rng, index, seed):
    cats = ["assign-null", "arg-null", "return-null", "nullable-ok",
            "pointer-ok"]
    cat = cats[index % len(cats)]
    p = ident(rng, "p")
    f = ident(rng, "f")
    v = rng.randrange(1, 99)
    if cat == "assign-null":
        src = (
            "#include <stddef.h>\n"
            "int main(void) {\n"
            "  int %s = %d;\n"
            "  int *%s;\n"
            "  %s = NULL;\n"
            "  return %s;\n"
            "}\n" % (f, v, p, p, f))
        act = {"op": "check", "args": CHECK_FLAGS + ["main.cp"],
               "expect": "reject",
               "contains": ["null constant assigned to non-nullable pointer"]}
    elif cat == "arg-null":
        src = (
            "#include <stddef.h>\n"
            "static void %s(int *%s) { (void)%s; }\n"
            "int main(void) { %s(NULL); return 0; }\n" % (f, p, p, f))
        act = {"op": "check", "args": CHECK_FLAGS + ["main.cp"],
               "expect": "reject",
               "contains": ["null constant passed to non-nullable pointer parameter"]}
    elif cat == "return-null":
        src = (
            "#include <stddef.h>\n"
            "static int *%s(void) { return NULL; }\n"
            "int main(void) { return %s() != NULL; }\n" % (f, f))
        act = {"op": "check", "args": CHECK_FLAGS + ["main.cp"],
               "expect": "reject",
               "contains": ["null constant returned from non-nullable pointer function"]}
    elif cat == "nullable-ok":
        src = (
            "#include <stddef.h>\n"
            "#include <cplus/cplus.h>\n"
            "CPLUS_NULLABLE int *%s = NULL;\n"
            "int main(void) {\n"
            "  %s = NULL;\n"
            "  return %s == NULL ? 0 : 1;\n"
            "}\n" % (p, p, p))
        act = {"op": "check", "args": CHECK_FLAGS + ["main.cp"],
               "expect": "accept"}
    else:  # pointer-ok
        getter = ident(rng, "get")
        src = (
            "#include <stddef.h>\n"
            "static int %s = %d;\n"
            "static int *%s(void) { return &%s; }\n"
            "int main(void) {\n"
            "  int *%s = %s();\n"
            "  return *%s == %d ? 0 : 1;\n"
            "}\n" % (f, v, getter, f, p, getter, p, v))
        act = {"op": "check", "args": CHECK_FLAGS + ["main.cp"],
               "expect": "accept"}
    return base_case("nullability", index, seed, {"main.cp": src}, [act], cat)


def gen_bounds(rng, index, seed):
    cats = ["const-oob", "negative-index", "for-oob", "in-bounds", "for-ok",
            "struct-field-oob", "matrix-oob", "matrix-ok"]
    cat = cats[index % len(cats)]
    a = ident(rng, "a")
    n = 4 + rng.randrange(0, 4)
    oob = n + rng.randrange(0, 3)
    src = None
    if cat == "const-oob":
        src = (
            "int main(void) {\n"
            "  int %s[%d] = {0};\n"
            "  return %s[%d];\n"
            "}\n" % (a, n, a, oob))
        act = {"op": "check", "args": CHECK_FLAGS + ["main.cp"],
               "expect": "reject", "contains": ["outside the bounds"]}
    elif cat == "negative-index":
        src = (
            "int main(void) {\n"
            "  int %s[%d] = {0};\n"
            "  return %s[-%d];\n"
            "}\n" % (a, n, a, 1 + rng.randrange(0, 3)))
        act = {"op": "check", "args": CHECK_FLAGS + ["main.cp"],
               "expect": "reject", "contains": ["negative array index"]}
    elif cat == "for-oob":
        src = (
            "int main(void) {\n"
            "  int %s[%d] = {0};\n"
            "  int s = 0;\n"
            "  for (int i = 0; i <= %d; i++) s += %s[i];\n"
            "  return s;\n"
            "}\n" % (a, n, n, a))
        act = {"op": "check", "args": CHECK_FLAGS + ["main.cp"],
               "expect": "reject", "contains": ["outside the bounds"]}
    elif cat == "in-bounds":
        src = (
            "int main(void) {\n"
            "  int %s[%d] = {0};\n"
            "  int i = %d;\n"
            "  %s[i] = 1;\n"
            "  return %s[i];\n"
            "}\n" % (a, n, n - 1, a, a))
        act = {"op": "check", "args": CHECK_FLAGS + ["main.cp"],
               "expect": "accept"}
    elif cat == "for-ok":
        src = (
            "int main(void) {\n"
            "  int %s[%d] = {0};\n"
            "  int s = 0;\n"
            "  for (int i = 0; i < %d; i++) s += %s[i];\n"
            "  return s;\n"
            "}\n" % (a, n, n, a))
        act = {"op": "check", "args": CHECK_FLAGS + ["main.cp"],
               "expect": "accept"}
    elif cat == "struct-field-oob":
        s_name = ident(rng, "S")
        src = (
            "struct %s { int %s[%d]; };\n"
            "int main(void) {\n"
            "  struct %s s = {{0}};\n"
            "  return s.%s[%d];\n"
            "}\n" % (s_name, a, n, s_name, a, oob))
        act = {"op": "check", "args": CHECK_FLAGS + ["main.cp"],
               "expect": "reject", "contains": ["outside the bounds"]}
    elif cat == "matrix-oob":
        src = (
            "int main(void) {\n"
            "  int %s[2][%d] = {{0}};\n"
            "  return %s[1][%d];\n"
            "}\n" % (a, n, a, n + 1))
        act = {"op": "check", "args": CHECK_FLAGS + ["main.cp"],
               "expect": "reject", "contains": ["outside the bounds"]}
    else:  # matrix-ok
        src = (
            "int main(void) {\n"
            "  int %s[2][%d] = {{0}};\n"
            "  %s[1][%d] = 1;\n"
            "  return %s[1][%d];\n"
            "}\n" % (a, n, a, n - 1, a, n - 1))
        act = {"op": "check", "args": CHECK_FLAGS + ["main.cp"],
               "expect": "accept"}
    return base_case("static-bounds", index, seed, {"main.cp": src}, [act], cat)


def gen_exceptions(rng, index, seed):
    cats = ["catch-runtime", "nested-runtime", "cleanup-bypass",
            "throw-in-callee"]
    cat = cats[index % len(cats)]
    msg = "boom-%x" % rng.randrange(0x10, 0xFFFF)
    code = rng.randrange(2, 60)
    if cat == "catch-runtime":
        src = (
            '#include <stdio.h>\n'
            '#include "cplus/cplus.h"\n'
            "int main(void) {\n"
            '  try { printf("before\\n"); throw "%s"; printf("after\\n"); }\n'
            '  catch (Exception ex) { printf("caught %%d %%s\\n", ex.code, ex.message); }\n'
            '  printf("done\\n");\n'
            "  return 0;\n"
            "}\n" % msg)
        act = {"op": "build_run",
               "args": ["--default", "--sanitize=none", "main.cp"],
               "expect_stdout": "before\ncaught 1 %s\ndone\n" % msg,
               "expect_rc": 0}
    elif cat == "nested-runtime":
        src = (
            '#include <stdio.h>\n'
            '#include "cplus/cplus.h"\n'
            "int main(void) {\n"
            "  try {\n"
            "    try { throw %d; }\n"
            '    catch (Exception e) { printf("inner %%d\\n", e.code); }\n'
            '    printf("middle\\n");\n'
            "  } catch (Exception e) { printf(\"outer\\n\"); }\n"
            '  printf("end\\n");\n'
            "  return 0;\n"
            "}\n" % code)
        act = {"op": "build_run",
               "args": ["--default", "--sanitize=none", "main.cp"],
               "expect_stdout": "inner %d\nmiddle\nend\n" % code,
               "expect_rc": 0}
    elif cat == "cleanup-bypass":
        r = ident(rng, "R")
        v = rng.randrange(1, 99)
        src = RAII_PRE % (r, r, r) + (
            "int main(void) {\n"
            '  try { %s a = {%d}; throw "%s"; }\n'
            "  catch (Exception e) { (void)e; }\n"
            "  return 0;\n"
            "}\n" % (r, v, msg))
        act = {"op": "check",
               "args": ["-fsyntax-only", "--sanitize=none",
                        "--diagnostics-format=json", "main.cp"],
               "expect": "reject", "contains": ["bypasses C+ cleanup"]}
    else:  # throw-in-callee: unwind from a callee into the caller's handler
        src = (
            '#include <stdio.h>\n'
            '#include "cplus/cplus.h"\n'
            "static void fail(int c) { throw c; }\n"
            "int main(void) {\n"
            '  try { fail(%d); printf("unreachable\\n"); }\n'
            '  catch (Exception e) { printf("caught %%d\\n", e.code); }\n'
            "  return 0;\n"
            "}\n" % code)
        act = {"op": "build_run",
               "args": ["--default", "--sanitize=none", "main.cp"],
               "expect_stdout": "caught %d\n" % code, "expect_rc": 0}
    return base_case("exceptions", index, seed, {"main.cp": src}, [act], cat)


def gen_cross_tu(rng, index, seed):
    cats = ["uaf", "double-free", "leak", "borrow-ok", "abi-mismatch",
            "abi-ok", "sibling-uaf", "abi-param-mismatch", "sibling-leak",
            "fnptr-param-ok", "fnptr-return-ok", "fnptr-mismatch"]
    cat = cats[index % len(cats)]
    f = ident(rng, "freeit")
    m = ident(rng, "mk")
    s = ident(rng, "shared")
    v = rng.randrange(1, 99)
    lib = (
        "#include <stdlib.h>\n"
        "void %s(void *p) { free(p); }\n"
        "void *%s(void) { return malloc(sizeof(int)); }\n"
        "int %s(void) { return %d; }\n" % (f, m, s, v))
    files = {"lib.cp": lib}
    actions = []
    if cat == "uaf":
        files["main.cp"] = (
            "#include <stdlib.h>\n"
            "void %s(void *p);\n"
            "int main(void) {\n"
            "  int *p = (int *)malloc(sizeof(int));\n"
            "  *p = %d;\n"
            "  %s(p);\n"
            "  return *p;\n"
            "}\n" % (f, v, f))
        actions.append({"op": "compile_obj",
                        "args": ["-c", "--sanitize=none", "lib.cp", "-o", "lib.o"]})
        actions.append({"op": "check",
                        "args": ["-fsyntax-only", "--sanitize=none",
                                 "--diagnostics-format=json", "main.cp",
                                 "lib.o"],
                        "expect": "reject", "contains": ["use-after-free"]})
    elif cat == "double-free":
        files["main.cp"] = (
            "#include <stdlib.h>\n"
            "void %s(void *p);\n"
            "int main(void) {\n"
            "  int *p = (int *)malloc(sizeof(int));\n"
            "  *p = %d;\n"
            "  free(p);\n"
            "  %s(p);\n"
            "  return 0;\n"
            "}\n" % (f, v, f))
        actions.append({"op": "compile_obj",
                        "args": ["-c", "--sanitize=none", "lib.cp", "-o", "lib.o"]})
        actions.append({"op": "check",
                        "args": ["-fsyntax-only", "--sanitize=none",
                                 "--diagnostics-format=json", "main.cp",
                                 "lib.o"],
                        "expect": "reject", "contains": ["double free"]})
    elif cat == "leak":
        files["main.cp"] = (
            "#include <stdlib.h>\n"
            "void *%s(void);\n"
            "int main(void) {\n"
            "  int *p = (int *)%s();\n"
            "  *p = %d;\n"
            "  return 0;\n"
            "}\n" % (m, m, v))
        actions.append({"op": "compile_obj",
                        "args": ["-c", "--sanitize=none", "lib.cp", "-o", "lib.o"]})
        actions.append({"op": "check",
                        "args": ["-fsyntax-only", "--sanitize=none",
                                 "--diagnostics-format=json", "main.cp",
                                 "lib.o"],
                        "expect": "reject", "contains": ["ownership leaked"]})
    elif cat == "borrow-ok":
        files["main.cp"] = (
            "#include <stdlib.h>\n"
            "void *%s(void);\n"
            "void %s(void *p);\n"
            "int main(void) {\n"
            "  int *p = (int *)%s();\n"
            "  *p = %d;\n"
            "  %s(p);\n"
            "  return 0;\n"
            "}\n" % (m, f, m, v, f))
        actions.append({"op": "compile_obj",
                        "args": ["-c", "--sanitize=none", "lib.cp", "-o", "lib.o"]})
        actions.append({"op": "check",
                        "args": ["-fsyntax-only", "--sanitize=none",
                                 "--diagnostics-format=json", "main.cp",
                                 "lib.o"],
                        "expect": "accept"})
    elif cat == "abi-mismatch":
        files["main.cp"] = (
            "double %s(void);\n"
            "int main(void) { return %s() != 0; }\n" % (s, s))
        actions.append({"op": "compile_obj",
                        "args": ["-c", "--sanitize=none", "lib.cp", "-o", "lib.o"]})
        actions.append({"op": "check",
                        "args": ["-fsyntax-only", "--sanitize=none",
                                 "--diagnostics-format=json", "main.cp",
                                 "lib.o"],
                        "expect": "reject", "contains": ["CPLUS-ABI"]})
    elif cat == "abi-ok":
        files["main.cp"] = (
            "#include <stdio.h>\n"
            "int %s(void);\n"
            "int main(void) { printf(\"%%d\\n\", %s()); return 0; }\n"
            % (s, s))
        actions.append({"op": "compile_obj",
                        "args": ["-c", "--sanitize=none", "lib.cp", "-o", "lib.o"]})
        actions.append({"op": "build_run",
                        "args": ["--default", "--sanitize=none", "main.cp",
                                 "lib.o"],
                        "expect_stdout": "%d\n" % v, "expect_rc": 0})
    elif cat == "abi-param-mismatch":
        files["main.cp"] = (
            "int %s(long a, long b);\n"
            "int main(void) { return %s(1, 2); }\n" % (s, s))
        actions.append({"op": "compile_obj",
                        "args": ["-c", "--sanitize=none", "lib.cp", "-o", "lib.o"]})
        actions.append({"op": "check",
                        "args": ["-fsyntax-only", "--sanitize=none",
                                 "--diagnostics-format=json", "main.cp",
                                 "lib.o"],
                        "expect": "reject",
                        "contains": ["CPLUS-ABI", "declaration mismatch"]})
    elif cat == "sibling-leak":
        files["main.cp"] = (
            "#include <stdlib.h>\n"
            "void *%s(void);\n"
            "int main(void) {\n"
            "  int *p = (int *)%s();\n"
            "  *p = %d;\n"
            "  return 0;\n"
            "}\n" % (m, m, v))
        actions.append({"op": "check",
                        "args": CHECK_FLAGS + ["main.cp", "lib.cp"],
                        "expect": "reject",
                        "contains": ["ownership leaked"],
                        "deterministic": False})
    elif cat == "fnptr-param-ok":
        files["lib.cp"] = (
            "int triple(int x) { return x * 3; }\n"
            "int apply(int (*fn)(int), int x) { return fn(x); }\n")
        files["main.cp"] = (
            "#include <stdio.h>\n"
            "int triple(int);\n"
            "int apply(int (*fn)(int), int x);\n"
            "int main(void) {\n"
            '  printf("%%d\\n", apply(triple, %d));\n'
            "  return 0;\n"
            "}\n" % (v % 30 + 1))
        actions.append({"op": "compile_obj",
                        "args": ["-c", "--sanitize=none", "lib.cp",
                                 "-o", "lib.o"]})
        actions.append({"op": "build_run",
                        "args": ["--default", "--sanitize=none", "main.cp",
                                 "lib.o"],
                        "expect_stdout": "%d\n" % ((v % 30 + 1) * 3),
                        "expect_rc": 0})
    elif cat == "fnptr-return-ok":
        files["lib.cp"] = (
            "int triple(int x) { return x * 3; }\n"
            "int (*getop(void))(int) { return triple; }\n")
        files["main.cp"] = (
            "#include <stdio.h>\n"
            "int (*getop(void))(int);\n"
            "int main(void) {\n"
            "  int (*f)(int) = getop();\n"
            '  printf("%d\\n", f(4));\n'
            "  return 0;\n"
            "}\n")
        actions.append({"op": "compile_obj",
                        "args": ["-c", "--sanitize=none", "lib.cp",
                                 "-o", "lib.o"]})
        actions.append({"op": "build_run",
                        "args": ["--default", "--sanitize=none", "main.cp",
                                 "lib.o"],
                        "expect_stdout": "12\n", "expect_rc": 0})
    elif cat == "fnptr-mismatch":
        files["lib.cp"] = (
            "int triple(int x) { return x * 3; }\n"
            "int take(int (*fn)(int)) { return fn(3); }\n")
        files["main.cp"] = (
            "int triple(int);\n"
            "int take(int (*fn)(long));\n"
            "int main(void) { return take(triple); }\n")
        actions.append({"op": "compile_obj",
                        "args": ["-c", "--sanitize=none", "lib.cp",
                                 "-o", "lib.o"]})
        actions.append({"op": "check",
                        "args": CHECK_FLAGS + ["main.cp"],
                        "expect": "reject"})
    else:  # sibling-uaf (summaries extracted from the sibling source)
        files["main.cp"] = (
            "#include <stdlib.h>\n"
            "void %s(void *p);\n"
            "int main(void) {\n"
            "  int *p = (int *)malloc(sizeof(int));\n"
            "  *p = %d;\n"
            "  %s(p);\n"
            "  return *p;\n"
            "}\n" % (f, v, f))
        actions.append({"op": "check",
                        "args": CHECK_FLAGS + ["main.cp", "lib.cp"],
                        "expect": "reject", "contains": ["use-after-free"],
                        "deterministic": False})
    return base_case("cross-tu", index, seed, files, actions, cat)


def gen_types(rng, index, seed):
    cats = ["resource-no-destructor", "resource-ok", "const-overflow",
            "const-narrow", "const-divzero", "unsigned-wrap-ok"]
    cat = cats[index % len(cats)]
    r = ident(rng, "R")
    v = rng.randrange(1, 99)
    if cat == "resource-no-destructor":
        src = (
            '#include "cplus/cplus.h"\n'
            "resource struct %s { int id; };\n"
            "int main(void) { %s r = {%d}; return r.id; }\n" % (r, r, v))
        act = {"op": "check", "args": CHECK_FLAGS + ["main.cp"],
               "expect": "reject",
               "contains": ["cannot extract interface manifest"]}
    elif cat == "resource-ok":
        src = (
            '#include "cplus/cplus.h"\n'
            "resource struct %s { int id; };\n"
            "void %s_drop(%s *r) { r->id = 0; }\n"
            "int main(void) { %s r = {%d}; return r.id; }\n"
            % (r, r, r, r, v))
        act = {"op": "check", "args": CHECK_FLAGS + ["main.cp"],
               "expect": "accept"}
    elif cat == "const-overflow":
        src = (
            "int main(void) { int x = 2147483647 + %d; return x; }\n"
            % rng.randrange(1, 999))
        act = {"op": "check", "args": CHECK_FLAGS + ["main.cp"],
               "expect": "reject", "contains": ["signed integer overflow"]}
    elif cat == "const-narrow":
        src = (
            "int main(void) { signed char c = %d; return c; }\n"
            % rng.randrange(300, 2000))
        act = {"op": "check", "args": CHECK_FLAGS + ["main.cp"],
               "expect": "reject", "contains": ["implicit conversion"]}
    elif cat == "const-divzero":
        src = "int main(void) { return 10 / 0; }\n"
        act = {"op": "check", "args": CHECK_FLAGS + ["main.cp"],
               "expect": "reject", "contains": ["division by zero"]}
    else:  # unsigned-wrap-ok: defined wraparound must be accepted
        src = (
            "int main(void) { unsigned u = 4294967295u + 1u; "
            "return u == 0u ? 0 : 1; }\n")
        act = {"op": "check", "args": CHECK_FLAGS + ["main.cp"],
               "expect": "accept"}
    return base_case("types", index, seed, {"main.cp": src}, [act], cat)


def gen_templates(rng, index, seed):
    cats = ["struct-field-int", "struct-field-double", "class-method",
            "function-template", "template-drop", "unknown-type-arg",
            "missing-field", "value-roundtrip"]
    cat = cats[index % len(cats)]
    b = ident(rng, "Box")
    c = ident(rng, "Counter")
    v = rng.randrange(1, 40)
    if cat == "struct-field-int":
        src = (
            "#include <stdio.h>\n"
            "template <typename T>\n"
            "struct %s { T value; };\n"
            "int main(void) {\n"
            "  %s<int> b;\n"
            "  b.value = %d;\n"
            '  printf("%%d\\n", b.value);\n'
            "  return 0;\n"
            "}\n" % (b, b, v))
        act = {"op": "build_run",
               "args": ["--default", "--sanitize=none", "main.cp"],
               "expect_stdout": "%d\n" % v, "expect_rc": 0}
    elif cat == "struct-field-double":
        src = (
            "#include <stdio.h>\n"
            "template <typename T>\n"
            "struct %s { T value; };\n"
            "int main(void) {\n"
            "  %s<double> b;\n"
            "  b.value = 2.5;\n"
            '  printf("%%.1f\\n", b.value);\n'
            "  return 0;\n"
            "}\n" % (b, b))
        act = {"op": "build_run",
               "args": ["--default", "--sanitize=none", "main.cp"],
               "expect_stdout": "2.5\n", "expect_rc": 0}
    elif cat == "class-method":
        src = (
            "#include <stdio.h>\n"
            "template <typename T>\n"
            "class %s {\n"
            "    T value;\n"
            "public:\n"
            "    %s(T start) { this->value = start; }\n"
            "    T get(void) { return this->value; }\n"
            "    void add(T amount) { this->value = this->value + amount; }\n"
            "};\n"
            "int main(void) {\n"
            "  %s<int> c = %s<int>(%d);\n"
            "  c.add(5);\n"
            '  printf("%%d\\n", c.get());\n'
            "  return 0;\n"
            "}\n" % (c, c, c, c, v))
        act = {"op": "build_run",
               "args": ["--default", "--sanitize=none", "main.cp"],
               "expect_stdout": "%d\n" % (v + 5), "expect_rc": 0}
    elif cat == "function-template":
        src = (
            "#include <stdio.h>\n"
            "template <typename T>\n"
            "T twice(T value) { return value + value; }\n"
            "int main(void) {\n"
            '  printf("%%d %%.1f\\n", twice(%d), twice(1.5));\n'
            "  return 0;\n"
            "}\n" % v)
        act = {"op": "build_run",
               "args": ["--default", "--sanitize=none", "main.cp"],
               "expect_stdout": "%d 3.0\n" % (v * 2), "expect_rc": 0}
    elif cat == "template-drop":
        src = (
            "#include <stdio.h>\n"
            "int drops = 0;\n"
            "class Buffer {\n"
            "    int value;\n"
            "public:\n"
            "    Buffer(int v) { this->value = v; }\n"
            "    int get(void) { return this->value; }\n"
            '    void drop(void) { drops = drops + 1; printf("drop %%d\\n", this->value); }\n'
            "};\n"
            "template <typename T>\n"
            "class %s {\n"
            "    T item;\n"
            "public:\n"
            "    %s(T value) { this->item = value; }\n"
            "    int peek(void) { return this->item.get(); }\n"
            "    void drop(void) { this->item.drop(); }\n"
            "};\n"
            "int main(void) {\n"
            "  { %s<Buffer> box = %s<Buffer>(Buffer(%d));\n"
            '    printf("peek %%d\\n", box.peek()); }\n'
            '  printf("drops %%d\\n", drops);\n'
            "  return 0;\n"
            "}\n" % (b, b, b, b, v))
        act = {"op": "build_run",
               "args": ["--default", "--sanitize=none", "main.cp"],
               "expect_stdout": "peek %d\ndrop %d\ndrops 1\n" % (v, v),
               "expect_rc": 0}
    elif cat == "unknown-type-arg":
        t = ident(rng, "Missing")
        src = (
            "template <typename T>\n"
            "struct %s { T value; };\n"
            "int main(void) { %s<%s> b; return 0; }\n" % (b, b, t))
        act = {"op": "check", "args": CHECK_FLAGS + ["main.cp"],
               "expect": "reject"}
    elif cat == "missing-field":
        src = (
            "template <typename T>\n"
            "struct %s { T value; };\n"
            "int main(void) { %s<int> b; b.%s = 1; return 0; }\n"
            % (b, b, ident(rng, "nope")))
        act = {"op": "check", "args": CHECK_FLAGS + ["main.cp"],
               "expect": "reject"}
    else:  # value-roundtrip: an instantiated struct is an ordinary value
        src = (
            "#include <stdio.h>\n"
            "template <typename T>\n"
            "struct %s { T value; };\n"
            "int main(void) {\n"
            "  %s<int> a;\n"
            "  a.value = %d;\n"
            "  %s<int> b = a;\n"
            '  printf("%%d\\n", b.value);\n'
            "  return 0;\n"
            "}\n" % (b, b, v, b))
        act = {"op": "build_run",
               "args": ["--default", "--sanitize=none", "main.cp"],
               "expect_stdout": "%d\n" % v, "expect_rc": 0}
    return base_case("templates", index, seed, {"main.cp": src}, [act], cat)


def gen_optimizer(rng, index, seed):
    cats = ["checked-arith", "array-loop", "struct-pointer", "raii-scope",
            "exception-catch", "template-box", "pointer-formation",
            "unsigned-wrap"]
    cat = cats[index % len(cats)]
    v = rng.randrange(1, 40)
    n = 4 + rng.randrange(0, 4)
    if cat == "checked-arith":
        src = (
            "#include <stdio.h>\n"
            "int main(void) {\n"
            "  volatile int a = %d;\n"
            "  int b = 3;\n"
            "  int c = (a * b) + a;\n"
            '  printf("%%d\\n", c);\n'
            "  return 0;\n"
            "}\n" % v)
        expected = "%d\n" % (v * 3 + v)
    elif cat == "array-loop":
        src = (
            "#include <stdio.h>\n"
            "int main(void) {\n"
            "  int a[%d];\n"
            "  for (int i = 0; i < %d; i++) a[i] = i * 2;\n"
            "  int s = 0;\n"
            "  for (int i = 0; i < %d; i++) s += a[i];\n"
            '  printf("%%d\\n", s);\n'
            "  return 0;\n"
            "}\n" % (n, n, n))
        expected = "%d\n" % sum(i * 2 for i in range(n))
    elif cat == "struct-pointer":
        src = (
            "#include <stdio.h>\n"
            "struct P { int x; int y; };\n"
            "int main(void) {\n"
            "  struct P s = {%d, %d};\n"
            "  struct P *p = &s;\n"
            '  printf("%%d\\n", p->x + p->y);\n'
            "  return 0;\n"
            "}\n" % (v, v + 1))
        expected = "%d\n" % (v + v + 1)
    elif cat == "raii-scope":
        r = ident(rng, "R")
        src = (RAII_PRE % (r, r, r) +
               "int main(void) {\n"
               "  %s a = {%d};\n"
               "  { %s b = {%d}; }\n"
               '  printf("END\\n");\n'
               "  return 0;\n"
               "}\n" % (r, v, r, v + 1))
        expected = "D%d\nEND\nD%d\n" % (v + 1, v)
    elif cat == "exception-catch":
        src = (
            '#include <stdio.h>\n'
            '#include "cplus/cplus.h"\n'
            "int main(void) {\n"
            '  try { printf("before\\n"); throw %d; printf("after\\n"); }\n'
            '  catch (Exception e) { printf("caught %%d\\n", e.code); }\n'
            '  printf("done\\n");\n'
            "  return 0;\n"
            "}\n" % (2 + (v % 20)))
        expected = "before\ncaught %d\ndone\n" % (2 + (v % 20))
    elif cat == "template-box":
        b = ident(rng, "Box")
        src = (
            "#include <stdio.h>\n"
            "template <typename T>\n"
            "struct %s { T value; };\n"
            "int main(void) {\n"
            "  %s<int> b;\n"
            "  b.value = %d;\n"
            '  printf("%%d\\n", b.value);\n'
            "  return 0;\n"
            "}\n" % (b, b, v))
        expected = "%d\n" % v
    elif cat == "pointer-formation":
        src = (
            "#include <stdio.h>\n"
            "int main(void) {\n"
            "  int a[%d];\n"
            "  for (int i = 0; i < %d; i++) a[i] = i + 1;\n"
            "  int *p = a + 2;\n"
            '  printf("%%d\\n", *p);\n'
            "  return 0;\n"
            "}\n" % (n, n))
        expected = "3\n"
    else:  # unsigned-wrap: defined wraparound at both optimization levels
        src = (
            "#include <stdio.h>\n"
            "int main(void) {\n"
            "  unsigned u = 4294967295u;\n"
            "  u = u + %du;\n"
            '  printf("%%u\\n", u);\n'
            "  return 0;\n"
            "}\n" % v)
        expected = "%d\n" % ((0xFFFFFFFF + v) & 0xFFFFFFFF)
    act = {"op": "build_run_opts",
           "args": ["--sanitize=none", "main.cp"],
           "expect_stdout": expected, "expect_rc": 0}
    return base_case("optimizer", index, seed, {"main.cp": src}, [act], cat)


def gen_concurrency(rng, index, seed):
    cats = ["shared-global", "volatile-shared", "missing-unlock",
            "lock-order-inversion", "stack-borrow",
            "shared-double-release", "safe-locked", "safe-atomic",
            "safe-early-return", "safe-distinct-heap"]
    cat = cats[index % len(cats)]
    v = rng.randrange(1, 9)
    pre = "#include <stdio.h>\n#include <pthread.h>\n"
    if cat == "shared-global":
        src = (pre +
               "static int g;\n"
               "static void *w(void *p) { (void)p; g++; return p; }\n"
               "int main(void) { pthread_t a = 0, b = 0;\n"
               "  pthread_create(&a, 0, w, 0); pthread_create(&b, 0, w, 0);\n"
               "  pthread_join(a, 0); pthread_join(b, 0);\n"
               "  return g == 2 ? 0 : 1; }\n")
        act = {"op": "check", "args": CHECK_FLAGS + ["main.cp"],
               "expect": "reject",
               "contains": ["multiple threads mutate shared global"]}
    elif cat == "volatile-shared":
        src = (pre +
               "static volatile int counter;\n"
               "static void *w(void *p) { (void)p; counter++; return p; }\n"
               "int main(void) { pthread_t a = 0, b = 0;\n"
               "  pthread_create(&a, 0, w, 0); pthread_create(&b, 0, w, 0);\n"
               "  pthread_join(a, 0); pthread_join(b, 0);\n"
               "  return counter == 2 ? 0 : 1; }\n")
        act = {"op": "check", "args": CHECK_FLAGS + ["main.cp"],
               "expect": "reject",
               "contains": ["multiple threads mutate shared global"]}
    elif cat == "missing-unlock":
        src = (pre +
               "static pthread_mutex_t m = PTHREAD_MUTEX_INITIALIZER;\n"
               "static int g;\n"
               "static void *w(void *p) { pthread_mutex_lock(&m); g++; return p; }\n"
               "int main(void) { pthread_t t = 0;\n"
               "  pthread_create(&t, 0, w, 0); pthread_join(t, 0);\n"
               "  return g == 1 ? 0 : 1; }\n")
        act = {"op": "check", "args": CHECK_FLAGS + ["main.cp"],
               "expect": "reject",
               "contains": ["still held on this return path"]}
    elif cat == "lock-order-inversion":
        src = (pre +
               "static pthread_mutex_t a = PTHREAD_MUTEX_INITIALIZER;\n"
               "static pthread_mutex_t b = PTHREAD_MUTEX_INITIALIZER;\n"
               "static void *w1(void *p) { (void)p; pthread_mutex_lock(&a); "
               "pthread_mutex_lock(&b); pthread_mutex_unlock(&b); "
               "pthread_mutex_unlock(&a); return p; }\n"
               "static void *w2(void *p) { (void)p; pthread_mutex_lock(&b); "
               "pthread_mutex_lock(&a); pthread_mutex_unlock(&a); "
               "pthread_mutex_unlock(&b); return p; }\n"
               "int main(void) { pthread_t t = 0;\n"
               "  pthread_create(&t, 0, w1, 0); pthread_join(t, 0);\n"
               "  pthread_create(&t, 0, w2, 0); pthread_join(t, 0);\n"
               "  return 0; }\n")
        act = {"op": "check", "args": CHECK_FLAGS + ["main.cp"],
               "expect": "reject",
               "contains": ["inconsistent lock order"]}
    elif cat == "stack-borrow":
        src = (pre +
               "struct scratch { int top; int data[8]; };\n"
               "static void *w(void *p) { struct scratch *s = (struct scratch *)p; "
               "s->data[s->top++] = 1; return p; }\n"
               "int main(void) { struct scratch local = {0}; pthread_t t = 0;\n"
               "  pthread_create(&t, 0, w, &local); pthread_join(t, 0);\n"
               "  return 0; }\n")
        act = {"op": "check", "args": CHECK_FLAGS + ["main.cp"],
               "expect": "reject",
               "contains": ["stack borrow passed to thread"]}
    elif cat == "shared-double-release":
        src = (pre +
               '#include "cplus/cplus.h"\n'
               "static void *shared_obj;\n"
               "static void *w(void *p) { (void)p; cplus_release(shared_obj); "
               "return p; }\n"
               "int main(void) { pthread_t a = 0, b = 0;\n"
               "  shared_obj = cplus_alloc(64);\n"
               "  pthread_create(&a, 0, w, 0); pthread_create(&b, 0, w, 0);\n"
               "  pthread_join(a, 0); pthread_join(b, 0); return 0; }\n")
        act = {"op": "check", "args": CHECK_FLAGS + ["main.cp"],
               "expect": "reject",
               "contains": ["double free of shared global"]}
    elif cat == "safe-locked":
        src = (pre +
               "static int g;\n"
               "static pthread_mutex_t m = PTHREAD_MUTEX_INITIALIZER;\n"
               "static void *w(void *p) { (void)p; pthread_mutex_lock(&m); g++; "
               "pthread_mutex_unlock(&m); return p; }\n"
               "int main(void) { pthread_t a = 0, b = 0;\n"
               "  pthread_create(&a, 0, w, 0); pthread_create(&b, 0, w, 0);\n"
               "  pthread_join(a, 0); pthread_join(b, 0);\n"
               '  printf("%d\\n", g); return 0; }\n')
        act = {"op": "build_run",
               "args": ["--default", "--sanitize=none", "main.cp"],
               "expect_stdout": "2\n", "expect_rc": 0}
    elif cat == "safe-atomic":
        src = (pre +
               "#include <stdatomic.h>\n"
               "static atomic_int c;\n"
               "static void *w(void *p) { (void)p; atomic_fetch_add(&c, 1); "
               "return p; }\n"
               "int main(void) { pthread_t a = 0, b = 0;\n"
               "  pthread_create(&a, 0, w, 0); pthread_create(&b, 0, w, 0);\n"
               "  pthread_join(a, 0); pthread_join(b, 0);\n"
               '  printf("%d\\n", atomic_load(&c)); return 0; }\n')
        act = {"op": "build_run",
               "args": ["--default", "--sanitize=none", "main.cp"],
               "expect_stdout": "2\n", "expect_rc": 0}
    elif cat == "safe-early-return":
        src = (pre +
               "static pthread_mutex_t m = PTHREAD_MUTEX_INITIALIZER;\n"
               "static int g;\n"
               "static void *w(void *p) { pthread_mutex_lock(&m);\n"
               "  if (p) { pthread_mutex_unlock(&m); return p; }\n"
               "  g++; pthread_mutex_unlock(&m); return p; }\n"
               "int main(void) { pthread_t t = 0;\n"
               "  pthread_create(&t, 0, w, 0); pthread_join(t, 0);\n"
               "  return g == 1 ? 0 : 1; }\n")
        act = {"op": "check", "args": CHECK_FLAGS + ["main.cp"],
               "expect": "accept"}
    else:  # safe-distinct-heap: each worker owns its allocation
        src = (pre +
               '#include "cplus/cplus.h"\n'
               "static void *w(void *p) { (void)p;\n"
               "  void *q = cplus_alloc(64);\n"
               "  if (q) cplus_release(q);\n"
               "  return p; }\n"
               "int main(void) { pthread_t a = 0, b = 0;\n"
               "  pthread_create(&a, 0, w, 0); pthread_create(&b, 0, w, 0);\n"
               "  pthread_join(a, 0); pthread_join(b, 0);\n"
               "  return 0; }\n")
        act = {"op": "check", "args": CHECK_FLAGS + ["main.cp"],
               "expect": "accept"}
    return base_case("concurrency", index, seed, {"main.cp": src}, [act], cat)


# ---------------------------------------------------------------------------
# Execution
# ---------------------------------------------------------------------------
def run_cmd(argv, cwd, timeout, env=None):
    try:
        p = subprocess.run(argv, cwd=cwd, stdout=subprocess.PIPE,
                           stderr=subprocess.PIPE, timeout=timeout, env=env)
        return p.returncode, p.stdout.decode("utf-8", "replace"), \
            p.stderr.decode("utf-8", "replace"), False
    except subprocess.TimeoutExpired as e:
        return None, (e.stdout or b"").decode("utf-8", "replace"), \
            (e.stderr or b"").decode("utf-8", "replace"), True


def diag_signature(payload):
    if not isinstance(payload, dict):
        return None
    diags = payload.get("diagnostics") or []
    return {
        "status": payload.get("status"),
        "exit_code": payload.get("exit_code"),
        "diagnostics": [
            (d.get("severity"), d.get("code"), d.get("message"), d.get("line"),
             d.get("column")) for d in diags
        ],
    }


def run_case(case, work_root, bin_path, timeout):
    """Run one case. Returns (ok, details dict)."""
    case_dir = work_root / case["name"]
    if case_dir.exists():
        shutil.rmtree(case_dir)
    case_dir.mkdir(parents=True)
    for rel, content in case["files"].items():
        dest = case_dir / rel
        dest.parent.mkdir(parents=True, exist_ok=True)
        dest.write_text(content)
    records = []
    for idx, action in enumerate(case["actions"]):
        op = action["op"]
        if op == "check":
            args = action["args"]
            rc, out, err, timed_out = run_cmd(
                [str(bin_path)] + args, case_dir, timeout)
            if timed_out:
                return False, {"stage": "action-%d" % idx,
                               "error": "timeout after %ss" % timeout}
            if rc not in (0, 1):
                return False, {"stage": "action-%d" % idx,
                               "error": "unexpected exit status %r" % rc,
                               "stderr": err[:2000]}
            try:
                payload = json.loads(out.strip().splitlines()[-1])
            except Exception:
                return False, {"stage": "action-%d" % idx,
                               "error": "missing/invalid JSON diagnostics",
                               "stdout": out[:1000], "stderr": err[:1000]}
            if payload.get("exit_code") != rc:
                return False, {"stage": "action-%d" % idx,
                               "error": "exit_code %r disagrees with process "
                                        "status %r" % (payload.get("exit_code"), rc)}
            combined = err + "\n" + out
            got = "accept" if rc == 0 else "reject"
            if got != action["expect"]:
                return False, {"stage": "action-%d" % idx,
                               "error": "verdict mismatch: expected %s, got %s"
                                        % (action["expect"], got),
                               "stdout": out[:1000], "stderr": err[:1000]}
            for needle in action.get("contains", []):
                if needle not in combined:
                    return False, {"stage": "action-%d" % idx,
                                   "error": "missing diagnostic %r" % needle,
                                   "stderr": err[:1000]}
            if action.get("deterministic", True):
                rc2, out2, err2, to2 = run_cmd(
                    [str(bin_path)] + args, case_dir, timeout)
                if to2:
                    return False, {"stage": "action-%d" % idx,
                                   "error": "determinism run timed out"}
                try:
                    payload2 = json.loads(out2.strip().splitlines()[-1])
                except Exception:
                    return False, {"stage": "action-%d" % idx,
                                   "error": "determinism run produced no JSON"}
                if rc2 != rc or diag_signature(payload) != diag_signature(payload2):
                    return False, {"stage": "action-%d" % idx,
                                   "error": "diagnostics are not deterministic",
                                   "first": out[:1000], "second": out2[:1000]}
            records.append({"op": op, "rc": rc, "expect": action["expect"]})
        elif op == "compile_obj":
            rc, out, err, timed_out = run_cmd(
                [str(bin_path)] + action["args"], case_dir, timeout)
            if timed_out or rc != 0:
                return False, {"stage": "action-%d" % idx,
                               "error": "library compile failed rc=%r" % rc,
                               "stderr": err[:1000]}
            records.append({"op": op, "rc": rc})
        elif op == "build_run":
            exe = case_dir / ("case-%d.bin" % idx)
            rc, out, err, timed_out = run_cmd(
                [str(bin_path)] + action["args"] + ["-o", str(exe)],
                case_dir, timeout)
            if timed_out or rc != 0:
                return False, {"stage": "action-%d" % idx,
                               "error": "build failed rc=%r" % rc,
                               "stderr": err[:1500]}
            rc2, out2, err2, to2 = run_cmd([str(exe)], case_dir, timeout)
            if to2:
                return False, {"stage": "action-%d" % idx,
                               "error": "built program timed out"}
            if rc2 != action.get("expect_rc", 0):
                return False, {"stage": "action-%d" % idx,
                               "error": "program exit %r != %r"
                                        % (rc2, action.get("expect_rc", 0)),
                               "stdout": out2[:1000], "stderr": err2[:1000]}
            if out2 != action["expect_stdout"]:
                return False, {"stage": "action-%d" % idx,
                               "error": "stdout mismatch: got %r expected %r"
                                        % (out2[:400], action["expect_stdout"][:400])}
            records.append({"op": op, "rc": rc2})
        elif op == "build_run_opts":
            outputs = []
            for mode, flag in (("o0", "--debug"), ("o2", "--release")):
                exe = case_dir / ("case-%d-%s.bin" % (idx, mode))
                rc, out, err, timed_out = run_cmd(
                    [str(bin_path)] + action["args"] + [flag, "-o", str(exe)],
                    case_dir, timeout)
                if timed_out or rc != 0:
                    return False, {"stage": "action-%d-%s" % (idx, mode),
                                   "error": "build failed rc=%r" % rc,
                                   "stderr": err[:1500]}
                rc2, out2, err2, to2 = run_cmd([str(exe)], case_dir, timeout)
                if to2:
                    return False, {"stage": "action-%d-%s" % (idx, mode),
                                   "error": "built program timed out"}
                if rc2 != action.get("expect_rc", 0):
                    return False, {"stage": "action-%d-%s" % (idx, mode),
                                   "error": "program exit %r != %r"
                                            % (rc2, action.get("expect_rc", 0)),
                                   "stdout": out2[:1000],
                                   "stderr": err2[:1000]}
                if out2 != action["expect_stdout"]:
                    return False, {"stage": "action-%d-%s" % (idx, mode),
                                   "error": "stdout mismatch: got %r expected %r"
                                            % (out2[:400],
                                               action["expect_stdout"][:400])}
                outputs.append((out2, rc2))
            if outputs[0] != outputs[1]:
                return False, {"stage": "action-%d" % idx,
                               "error": "optimizer disagreement: --debug %r "
                                        "vs --release %r"
                                        % (outputs[0], outputs[1])}
            records.append({"op": op, "rc": outputs[0][1],
                            "modes": ["--debug", "--release"]})
        else:
            return False, {"stage": "action-%d" % idx,
                           "error": "unknown action op %r" % op}
    return True, {"actions": records}


def minimize_case(case, work_root, bin_path, timeout, max_checks=40):
    """Line-wise delta debugging on the first source file for a failing case."""
    first = next(iter(case["files"]))
    original = case["files"][first].splitlines(keepends=True)
    probe = pathlib.Path(work_root) / (case["name"] + "-min")
    if probe.exists():
        shutil.rmtree(probe)
    probe.mkdir(parents=True)
    checks = [0]

    def still_fails(lines):
        if checks[0] >= max_checks:
            return False
        checks[0] += 1
        cand = dict(case)
        cand["files"] = dict(case["files"])
        cand["files"][first] = "".join(lines)
        cand["name"] = case["name"] + "-min"
        ok, _ = run_case(cand, probe, bin_path, timeout)
        return not ok

    lines = original[:]
    changed = True
    while changed and checks[0] < max_checks:
        changed = False
        for i in range(len(lines)):
            if checks[0] >= max_checks:
                break
            trial = lines[:i] + lines[i + 1:]
            if trial and still_fails(trial):
                lines = trial
                changed = True
                break
    return "".join(lines)


def mutate_source(src, rng):
    toks = ["{", "}", "(", ")", "[", "]", "/*", "*/", "//", "\"", "'", "\\",
            "\n", "#if", "#endif", "#define", "\0", "resource", "owned",
            "managed", "move", "borrow", "nullptr", "try", "catch", "throw",
            "0x", "1e", "class", "defer", "free", "malloc", "NULL"]
    s = src
    rounds = 1 + rng.randrange(0, 4)
    for _ in range(rounds):
        op = rng.randrange(0, 6)
        pos = rng.randrange(0, len(s) + 1) if s else 0
        if op == 0:
            s = s[:pos] + toks[rng.randrange(len(toks))] + s[pos:]
        elif op == 1 and s:
            n = 1 + rng.randrange(0, 8)
            s = s[:pos] + s[pos + n:]
        elif op == 2 and s:
            n = 1 + rng.randrange(0, 16)
            s = s[:pos] + s[pos:pos + n] + s[pos:]
        elif op == 3 and s:
            i = rng.randrange(len(s))
            s = s[:i] + "{}()[]\"'\\/#"[rng.randrange(11)] + s[i + 1:]
        elif op == 4 and s:
            s = s[:rng.randrange(len(s) + 1)]
        else:
            s = s[:pos] + chr(rng.randrange(0, 256)) + s[pos:]
    return s


def run_mutation_stage(args, work_root, bin_path, timeout):
    seed_dir = pathlib.Path(args.seeds_dir)
    seeds = []
    for p in sorted(seed_dir.rglob("*")):
        if p.is_file() and p.suffix in (".cp", ".c", ".hp"):
            seeds.append((str(p.relative_to(seed_dir)), p.read_text(errors="replace")))
    if not seeds:
        return {"ran": 0, "failures": [], "status": "SKIPPED-no-seeds"}
    mut_root = work_root / "mutation"
    mut_root.mkdir(parents=True, exist_ok=True)
    failures = []
    completed = 0
    for i in range(args.mutations):
        case_seed = (args.base_seed + i * 0x9E3779B1) & 0xFFFFFFFF
        rng = random.Random(case_seed)
        name, base = seeds[rng.randrange(len(seeds))]
        src = mutate_source(base, rng)
        case_dir = mut_root / ("m%04d-%08x" % (i, case_seed))
        case_dir.mkdir(parents=True, exist_ok=True)
        (case_dir / "main.cp").write_text(src)
        rc, out, err, timed_out = run_cmd(
            [str(bin_path), "-fsyntax-only", "--strict", "--sanitize=none",
             "--diagnostics-format=json", "main.cp"], case_dir, timeout)
        bad = None
        if timed_out:
            bad = "hang: exceeded %ss" % timeout
        elif rc not in (0, 1):
            bad = "crash or unexpected exit status %r" % rc
        else:
            try:
                payload = json.loads(out.strip().splitlines()[-1])
            except Exception:
                bad = "missing JSON diagnostics"
            else:
                rc2, out2, err2, to2 = run_cmd(
                    [str(bin_path), "-fsyntax-only", "--strict",
                     "--sanitize=none", "--diagnostics-format=json", "main.cp"],
                    case_dir, timeout)
                if to2 or rc2 != rc:
                    bad = "second run disagreed (rc %r vs %r, timeout=%s)" % (
                        rc, rc2, to2)
                else:
                    try:
                        payload2 = json.loads(out2.strip().splitlines()[-1])
                    except Exception:
                        bad = "second run missing JSON diagnostics"
                    else:
                        if diag_signature(payload) != diag_signature(payload2):
                            bad = "diagnostics are not deterministic"
        if bad:
            failures.append({"mutation_index": i, "seed": case_seed,
                             "base_seed_file": name, "error": bad,
                             "dir": str(case_dir)})
            (case_dir / "failure.txt").write_text(bad + "\n")
        else:
            shutil.rmtree(case_dir, ignore_errors=True)
        completed += 1
    return {"ran": completed, "failures": failures}


def save_failure(case, detail, minimized, failures_root):
    out = failures_root / case["subsystem"] / case["name"]
    if out.exists():
        shutil.rmtree(out)
    out.mkdir(parents=True)
    for rel, content in case["files"].items():
        dest = out / rel
        dest.parent.mkdir(parents=True, exist_ok=True)
        dest.write_text(content)
    if minimized is not None:
        first = next(iter(case["files"]))
        (out / ("minimized-" + first)).write_text(minimized)
    meta = {
        "name": case["name"],
        "subsystem": case["subsystem"],
        "seed": case["seed"],
        "note": case.get("note", ""),
        "detail": detail,
        "repro": "python3 tests/compiler/fuzz/semantic_fuzz.py --replay-file %s"
                 " --subsystem %s" % (out, case["subsystem"]),
    }
    (out / "case.json").write_text(json.dumps(meta, indent=2) + "\n")
    return out


def load_manifest(path):
    data = json.loads(pathlib.Path(path).read_text())
    data.setdefault("name", pathlib.Path(path).stem)
    data.setdefault("subsystem", "corpus")
    data.setdefault("seed", 0)
    data.setdefault("files", {})
    data.setdefault("actions", [])
    return data


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--subsystems", default=",".join(SUBSYSTEMS))
    ap.add_argument("--cases", type=int, default=12,
                    help="cases per subsystem (default 12)")
    ap.add_argument("--seed", default="0x5EED1234")
    ap.add_argument("--workers", type=int, default=4)
    ap.add_argument("--timeout", type=int, default=25)
    ap.add_argument("--results", default=str(HERE / "results" / "semantic"))
    ap.add_argument("--cplus-bin", default=os.environ.get("CPLUS_BIN",
                                                          str(ROOT / "build" / "c+")))
    ap.add_argument("--mutations", type=int, default=0,
                    help="mutated seed inputs through the driver")
    ap.add_argument("--seeds-dir", default=str(HERE / "seeds"))
    ap.add_argument("--replay-corpus", default="")
    ap.add_argument("--replay-file", default="")
    ap.add_argument("--minimize", action="store_true")
    ap.add_argument("--strict", action="store_true",
                    default=os.environ.get("FUZZ_STRICT", "").strip().lower()
                    in ("1", "true", "yes"))
    args = ap.parse_args()

    bin_path = pathlib.Path(args.cplus_bin).resolve()
    if not bin_path.exists():
        print("error: C+ compiler not found at %s" % bin_path, file=sys.stderr)
        return 1
    base_seed = int(args.seed, 0)
    results = pathlib.Path(args.results)
    results.mkdir(parents=True, exist_ok=True)
    work_root = results / "work"
    failures_root = results / "failures"
    work_root.mkdir(parents=True, exist_ok=True)
    failures_root.mkdir(parents=True, exist_ok=True)

    cases = []
    if args.replay_corpus:
        corpus_dir = pathlib.Path(args.replay_corpus)
        for path in sorted(corpus_dir.glob("*.json")):
            cases.append(load_manifest(path))
    elif args.replay_file:
        manifest_path = pathlib.Path(args.replay_file)
        if manifest_path.is_dir() and (manifest_path / "case.json").exists():
            manifest_path = manifest_path / "case.json"
        data = load_manifest(manifest_path)
        # The sources on disk may have been minimized after the manifest was
        # saved; prefer them when present.
        for rel in list(data["files"].keys()):
            candidate = manifest_path.parent / rel
            if candidate.exists():
                data["files"][rel] = candidate.read_text()
        cases.append(data)
    else:
        subsystems = [s for s in args.subsystems.split(",") if s]
        for s in subsystems:
            if s not in SUBSYSTEMS:
                print("error: unknown subsystem %r" % s, file=sys.stderr)
                return 2
        for s_index, subsystem in enumerate(subsystems):
            for i in range(args.cases):
                case_seed = (base_seed + s_index * 0x100000 +
                             i * 0x9E3779B1) & 0xFFFFFFFF
                cases.append(make_case(subsystem, i, case_seed))

    started = time.time()
    records = []
    failures = []
    with concurrent.futures.ThreadPoolExecutor(max_workers=args.workers) as pool:
        future_map = {
            pool.submit(run_case, c, work_root, bin_path, args.timeout): c
            for c in cases
        }
        for fut in concurrent.futures.as_completed(future_map):
            case = future_map[fut]
            ok, detail = fut.result()
            records.append({"name": case["name"], "subsystem": case["subsystem"],
                            "seed": case["seed"], "ok": ok,
                            "detail": detail})
            if not ok:
                minimized = None
                if args.minimize and case["actions"]:
                    minimized = minimize_case(case, work_root, bin_path,
                                              args.timeout)
                out = save_failure(case, detail, minimized, failures_root)
                failures.append({"name": case["name"],
                                 "subsystem": case["subsystem"],
                                 "seed": case["seed"], "dir": str(out),
                                 "error": detail.get("error", "")})
                print("FAIL %s: %s" % (case["name"], detail.get("error", "")),
                      file=sys.stderr)
            else:
                print("ok   %-36s %s" % (case["name"], case["subsystem"]))

    mutation_summary = None
    if args.mutations and not (args.replay_corpus or args.replay_file):
        args.base_seed = base_seed
        mutation_summary = run_mutation_stage(args, work_root, bin_path,
                                              args.timeout)
        for f in mutation_summary["failures"]:
            failures.append(f)
            print("FAIL mutation %s: %s" % (f["seed"], f["error"]),
                  file=sys.stderr)

    by_subsystem = {}
    for r in records:
        entry = by_subsystem.setdefault(r["subsystem"],
                                        {"total": 0, "failed": 0})
        entry["total"] += 1
        if not r["ok"]:
            entry["failed"] += 1
    summary = {
        "cplus_bin": str(bin_path),
        "base_seed": hex(base_seed),
        "cases": len(cases),
        "passed": len(records) - sum(1 for r in records if not r["ok"]),
        "failed": sum(1 for r in records if not r["ok"]),
        "by_subsystem": by_subsystem,
        "failures": failures,
        "mutations": mutation_summary,
        "seconds": round(time.time() - started, 2),
    }
    (results / "summary.json").write_text(json.dumps(summary, indent=2) + "\n")
    print("\nsemantic fuzz: %d cases, %d passed, %d failed, %.1fs"
          % (summary["cases"], summary["passed"], summary["failed"],
             summary["seconds"]))
    if mutation_summary:
        print("mutations: %d ran, %d failed"
              % (mutation_summary["ran"],
                 len(mutation_summary["failures"])))
    if failures:
        print("failure artifacts under %s" % failures_root)
        return 1 if args.strict else 0
    return 0


if __name__ == "__main__":
    sys.exit(main())
