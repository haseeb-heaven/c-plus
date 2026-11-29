#!/usr/bin/env python3
"""Line-mapping regression for lowered C.

Every multi-line block injected by disjoint-bounds instrumentation must be
followed by a #line directive restoring the original file and line, so Clang
diagnostics, runtime traps and debuggers point at the user's source.
This is issue #252 tooling-acceptance evidence for debugger/diagnostic paths.

Run: CPLUS_BIN=$PWD/build/c+ python3 tests/compiler/line_mapping/run_suite.py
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

SOURCE = """#include <stdio.h>
int main(void){ int x=3; int *p=&x; printf("LINE=%d\\n",__LINE__); return *p-3; }
"""

# A translation unit that combines disjoint-bounds wrappers with RAII cleanup
# injection at several nested scope exits. The early function has an exact
# __LINE__ that must survive the bounds wrapper injected into its body.
NESTED_SOURCE = """#include <stdio.h>
int early(void){ printf("E%d\\n", __LINE__); return 0; }
resource struct R { int id; };
void R_drop(R *r){ printf("D%d\\n", r->id); }
int main(void){
  R a = {1};
  int x = 3;
  int *p = &x;
  { R b = {2};
    { if (*p == 3) (void)0; }
  }
  return *p - 3 + early();
}
"""

LINE_RE = re.compile(r'#line\s+(\d+)\s+"([^"]+)"')


def directive_path(line):
    m = LINE_RE.match(line.strip())
    return m.group(2) if m else None


def mapped_neighbours(lines):
    """Map each generated line index to the closest #line file before/after it.

    One bracketing directive pair can cover several injected statements, so the
    nearest directive on each side is the mapping that matters for debuggers.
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


def run(argv, timeout=120):
    try:
        p = subprocess.run(argv, env=ENV, stdout=subprocess.PIPE,
                           stderr=subprocess.STDOUT, timeout=timeout)
        return p.returncode, p.stdout.decode(errors="replace")
    except subprocess.TimeoutExpired as e:
        return None, (e.stdout or b"").decode(errors="replace")


def baseline_case(d):
    src = os.path.join(d, "line.c")
    lowered = os.path.join(d, "line.lowered.c")
    exe = os.path.join(d, "line.bin")
    with open(src, "w") as f:
        f.write(SOURCE)

    detail = []
    rc, out = run([BIN, "build", "--default", "--sanitize=none", src,
                   "--emit-c", lowered, "-o", exe,
                   "--", "-fcplus-disjoint-bounds"])
    ok = rc == 0 and os.path.exists(lowered)
    detail.append("build_rc=%s %s" % (rc, out[:400]))

    if ok:
        with open(lowered) as f:
            text = f.read()
        lines = text.splitlines()
        # The baseline mapping must name the original source, not a
        # generated temporary.
        baseline = '#line 1 "%s"' % src
        start = lines.index(baseline) if baseline in lines else -1
        ok = start >= 0
        detail.append("baseline_index=%d" % start)

        # Injected statements in the user-source region must restore the
        # original path before the next user token. Prelude helpers are
        # intentionally mapped to the synthetic instrumentation filename.
        if start >= 0:
            for n, line in enumerate(lines[start:]):
                if "cplus_shadow_" not in line or "extern" in line:
                    continue
                window = "\n".join(lines[start + n + 1:start + n + 5])
                restored = re.search(r'#line (\d+) "([^"]+)"', window)
                if not restored or restored.group(2) != src:
                    ok = False
                    detail.append("no restore after line %d: %r" %
                                  (start + n + 1, line))

        rc, out = run([exe])
        ok = ok and rc == 0 and "LINE=2" in out
        detail.append("run_rc=%s stdout=%r" % (rc, out))

    return ok, detail


def nested_restore_case(d):
    src = os.path.join(d, "nested.cp")
    lowered = os.path.join(d, "nested.lowered.c")
    exe = os.path.join(d, "nested.bin")
    with open(src, "w") as f:
        f.write(NESTED_SOURCE)

    detail = []
    rc, out = run([BIN, "build", "--default", "--sanitize=none", src,
                   "--emit-c", lowered, "-o", exe,
                   "--", "-fcplus-disjoint-bounds"])
    ok = (rc == 0 and os.path.exists(lowered) and os.path.exists(exe))
    detail.append("build_rc=%s %s" % (rc, out[:400]))

    if ok:
        with open(lowered) as f:
            lines = f.read().splitlines()
        baseline = '#line 1 "%s"' % src
        start = lines.index(baseline) if baseline in lines else -1
        ok = start >= 0
        detail.append("baseline_index=%d" % start)
        if start >= 0:
            before, after = mapped_neighbours(lines)
            bad = []
            shadows = cleanups = 0
            for n, line in enumerate(lines):
                if n <= start:
                    continue
                if "cplus_shadow_" in line and "extern" not in line:
                    shadows += 1
                    if before[n] != src or after[n] != src:
                        bad.append(n + 1)
                elif "R_drop(&" in line:
                    cleanups += 1
                    if before[n] != src or after[n] != src:
                        bad.append(n + 1)
            leaks = [n + 1 for n in range(start, len(lines))
                     if directive_path(lines[n]) and
                     directive_path(lines[n]) != src]
            detail.append("shadows=%d cleanups=%d unmapped=%s leaked=%s" %
                          (shadows, cleanups, bad, leaks))
            ok = ok and shadows >= 1 and cleanups >= 3 and not bad and not leaks

        rc, out = run([exe])
        detail.append("run_rc=%s stdout=%r" % (rc, out))
        ok = ok and rc == 0 and "E2" in out and "D2" in out and "D1" in out

    return ok, detail


def main():
    if not os.path.exists(BIN):
        print("missing compiler: " + BIN)
        return 2
    cases = [("baseline_mapping", baseline_case),
             ("nested_scope_bounds_restore", nested_restore_case)]
    fails = []
    with tempfile.TemporaryDirectory() as d:
        for name, fn in cases:
            sub = os.path.join(d, name)
            os.makedirs(sub)
            ok, detail = fn(sub)
            print("%-28s %s" % (name, "PASS" if ok else "FAIL"))
            if not ok:
                for line in detail:
                    print("  " + line)
                fails.append(name)
    if fails:
        print("line_mapping: %d case(s) failed" % len(fails))
        return 1
    print("line_mapping: %d cases, %d passed, 0 failed" %
          (len(cases), len(cases)))
    return 0


if __name__ == "__main__":
    sys.exit(main())
