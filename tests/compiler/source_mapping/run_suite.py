#!/usr/bin/env python3
"""End-to-end source-mapping regression.

Verifies that a deliberate syntax error and a deliberate runtime out-of-bounds
access placed on line 42 of a source file are reported at that source line,
that injected RAII cleanup is preceded by a #line directive, and that nested
scope / bounds-wrapper injections keep mapping to the original .cp file.
This is issue #252 tooling-acceptance evidence for debugger/diagnostic paths.

Run: CPLUS_BIN=$PWD/build/c+ python3 tests/compiler/source_mapping/run_suite.py
"""
import os
import re
import subprocess
import sys
import tempfile

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", "..", ".."))
BIN = os.environ.get("CPLUS_BIN", os.path.join(ROOT, "build", "c+"))
ENV = dict(os.environ)
ENV.pop("SDKROOT", None)
ENV.pop("CPLUS_CLANG", None)

LINE_RE = re.compile(r'#line\s+(\d+)\s+"([^"]+)"')


def directive_path(line):
    m = LINE_RE.match(line.strip())
    return m.group(2) if m else None


def mapped_neighbours(lines):
    """Map each generated line index to the closest #line file before/after it.

    Injections are emitted as a block (several statements can share one
    bracketing pair of directives), so the nearest directive on each side is
    the meaningful mapping rather than the immediately adjacent physical line.
    """
    before = [None] * len(lines)
    after = [None] * len(lines)
    last = None
    for n, line in enumerate(lines):
        path = directive_path(line)
        if path:
            last = path
        before[n] = last
    last = None
    for n in range(len(lines) - 1, -1, -1):
        path = directive_path(lines[n])
        if path:
            last = path
        after[n] = last
    return before, after


def run(argv, timeout=180):
    try:
        p = subprocess.run(argv, env=ENV, stdout=subprocess.PIPE,
                           stderr=subprocess.STDOUT, timeout=timeout)
        return p.returncode, p.stdout.decode(errors="replace")
    except subprocess.TimeoutExpired as e:
        return None, (e.stdout or b"").decode(errors="replace")


def syntax_case(d):
    src = os.path.join(d, "syntax.cp")
    with open(src, "w") as f:
        for n in range(1, 42):
            f.write("int filler_%d;\n" % n)
        f.write("int broken = ;\n")
    rc, out = run([BIN, "build", "--default", "--sanitize=none", src,
                   "-o", os.path.join(d, "syntax.bin")])
    ok = rc != 0 and re.search(r"syntax\.cp:42:", out) is not None
    return ok, "rc=%s %s" % (rc, out[:400])


def ubsan_case(d):
    src = os.path.join(d, "oob.cp")
    with open(src, "w") as f:
        f.write("#include <stdio.h>\nstatic int f(int idx){\n"
                "  int a[4] = {1,2,3,4};\n")
        for _ in range(4, 42):
            f.write("  ;\n")
        f.write("  return a[idx];\n}\n"
                "int main(int argc, char **argv){ (void)argv; "
                "return f(argc + 8); }\n")
    exe = os.path.join(d, "oob.bin")
    rc, out = run([BIN, "build", "--legacy-c", "--sanitize=undefined",
                   "--no-werror", src, "-o", exe])
    if rc != 0 or not os.path.exists(exe):
        return False, "build_rc=%s %s" % (rc, out[:400])
    rc, out = run([exe])
    ok = (rc != 0 and "runtime error" in out and
          re.search(r"oob\.cp:42:", out) is not None)
    return ok, "run_rc=%s %s" % (rc, out[:400])


def injection_case(d):
    src = os.path.join(d, "raii.cp")
    lowered = os.path.join(d, "raii.c")
    with open(src, "w") as f:
        f.write('#include <stdio.h>\n'
                'resource struct R { int id; };\n'
                'void R_drop(R *r){ printf("D%d\\n", r->id); r->id = 0; }\n'
                'int main(void){ R a = {1}; { R b = {2}; } return a.id; }\n')
    rc, out = run([BIN, "build", "--default", "--sanitize=none", src,
                   "--emit-c", lowered, "-o", os.path.join(d, "raii.bin")])
    if rc != 0 or not os.path.exists(lowered):
        return False, "build_rc=%s %s" % (rc, out[:400])
    with open(lowered) as f:
        lines = f.read().splitlines()
    missing = []
    for n, line in enumerate(lines):
        if "R_drop(&" in line or "cplus_zero(&" in line:
            if n == 0 or not lines[n - 1].startswith("#line "):
                missing.append(n + 1)
    ok = not missing
    return ok, "unmapped_injections=%s" % missing


def nested_scope_cleanup_case(d):
    src = os.path.join(d, "nested.cp")
    lowered = os.path.join(d, "nested.c")
    with open(src, "w") as f:
        f.write('#include <stdio.h>\n'
                'resource struct R { int id; };\n'
                'void R_drop(R *r){ printf("D%d\\n", r->id); }\n'
                'int main(void){\n'
                '  R a = {1};\n'
                '  { R b = {2};\n'
                '    { R c = {3};\n'
                '      if (a.id) { R d = {4}; }\n'
                '    }\n'
                '  }\n'
                '  return a.id;\n'
                '}\n')
    rc, out = run([BIN, "build", "--default", "--sanitize=none", src,
                   "--emit-c", lowered, "-o", os.path.join(d, "nested.bin")])
    if rc != 0 or not os.path.exists(lowered):
        return False, "build_rc=%s %s" % (rc, out[:400])
    with open(lowered) as f:
        lines = f.read().splitlines()
    before, after = mapped_neighbours(lines)
    unmapped = [n + 1 for n, line in enumerate(lines)
                if "R_drop(&" in line and (before[n] != src or after[n] != src)]
    count = sum(1 for line in lines if "R_drop(&" in line)
    leaks = [n + 1 for n, line in enumerate(lines)
             if directive_path(line) and directive_path(line) != src]
    ok = count == 5 and not unmapped and not leaks
    return ok, "cleanups=%d unmapped=%s leaked=%s" % (count, unmapped, leaks)


def bounds_wrapper_cleanup_case(d):
    src = os.path.join(d, "bounds.cp")
    lowered = os.path.join(d, "bounds.c")
    exe = os.path.join(d, "bounds.bin")
    with open(src, "w") as f:
        f.write('#include <stdio.h>\n'
                'resource struct R { int id; };\n'
                'void R_drop(R *r){ printf("D%d\\n", r->id); }\n'
                'int main(void){\n'
                '  R a = {1};\n'
                '  int x = 3;\n'
                '  int *p = &x;\n'
                '  { R b = {2}; if (*p == 3) printf("P\\n"); }\n'
                '  return *p - 3;\n'
                '}\n')
    rc, out = run([BIN, "build", "--default", "--sanitize=none", src,
                   "--emit-c", lowered, "-o", exe,
                   "--", "-fcplus-disjoint-bounds"])
    if rc != 0 or not os.path.exists(lowered) or not os.path.exists(exe):
        return False, "build_rc=%s %s" % (rc, out[:400])
    with open(lowered) as f:
        lines = f.read().splitlines()
    baseline = '#line 1 "%s"' % src
    start = lines.index(baseline) if baseline in lines else -1
    ok = start >= 0
    detail = ["baseline_index=%d" % start]
    if start >= 0:
        before, after = mapped_neighbours(lines)
        bad = []
        cleanups = shadows = 0
        for n, line in enumerate(lines):
            if n <= start:
                continue
            if "R_drop(&" in line:
                cleanups += 1
                if before[n] != src or after[n] != src:
                    bad.append(n + 1)
            elif "cplus_shadow_" in line and "extern" not in line:
                shadows += 1
                if before[n] != src or after[n] != src:
                    bad.append(n + 1)
        leaks = [n + 1 for n in range(start, len(lines))
                 if directive_path(lines[n]) and directive_path(lines[n]) != src]
        detail.append("cleanups=%d shadows=%d unmapped=%s leaked=%s" %
                      (cleanups, shadows, bad, leaks))
        ok = ok and cleanups >= 2 and shadows >= 1 and not bad and not leaks
    rc, out = run([exe])
    detail.append("run_rc=%s stdout=%r" % (rc, out))
    ok = ok and rc == 0 and "D2" in out and "D1" in out
    return ok, " ".join(detail)


def diagnostic_original_cp_case(d):
    src = os.path.join(d, "diag.cp")
    with open(src, "w") as f:
        f.write('#include <stdio.h>\n'
                'int broken_early(void){ int broken = ; return 0; }\n'
                'resource struct R { int id; };\n'
                'void R_drop(R *r){ printf("D%d\\n", r->id); }\n'
                'int main(void){ R a = {1}; { R b = {2}; } return a.id; }\n')
    rc, out = run([BIN, "build", "--default", "--sanitize=none", src,
                   "-o", os.path.join(d, "diag.bin")])
    ok = (rc != 0 and re.search(r"diag\.cp:2:", out) is not None and
          "error:" in out)
    return ok, "rc=%s %s" % (rc, out[:400])


def main():
    if not os.path.exists(BIN):
        print("missing compiler: " + BIN)
        return 2
    cases = [("syntax_line_42", syntax_case),
             ("ubsan_line_42", ubsan_case),
             ("injected_cleanup_mapping", injection_case),
             ("nested_scope_cleanup_mapping", nested_scope_cleanup_case),
             ("bounds_wrapper_cleanup_mapping", bounds_wrapper_cleanup_case),
             ("diagnostic_original_cp_line", diagnostic_original_cp_case)]
    fails = []
    with tempfile.TemporaryDirectory() as d:
        for name, fn in cases:
            sub = os.path.join(d, name)
            os.makedirs(sub)
            ok, detail = fn(sub)
            print("%-28s %s" % (name, "PASS" if ok else "FAIL"))
            if not ok:
                print("  " + detail)
                fails.append(name)
    if fails:
        print("source_mapping: %d case(s) failed" % len(fails))
        return 1
    print("source_mapping: %d cases, %d passed, 0 failed" %
          (len(cases), len(cases)))
    return 0


if __name__ == "__main__":
    sys.exit(main())
