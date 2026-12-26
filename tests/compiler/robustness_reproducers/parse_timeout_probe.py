#!/usr/bin/env python3
"""Bounded probe for deeply nested unmatched braces (CPLU-126).

Measured on HEAD 482403a6: 1000 opens 2.0s, 2000 opens 6.4s, 3000 opens
14.4s, 5000 opens >5s (all -fsyntax-only); --legacy-c stays ~0.5s.
Writes the generated input to a temporary file and kills the compiler when
the bound expires so the probe never runs away.
"""
import os
import subprocess
import sys
import tempfile
import time

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", "..", ".."))
BIN = os.environ.get("CPLUS_BIN", os.path.join(ROOT, "build", "c+"))
COUNT = int(os.environ.get("DEPTH", "3000"))
BOUND = float(os.environ.get("BOUND_SECONDS", "10"))


def main():
    with tempfile.NamedTemporaryFile("w", suffix=".cp", delete=False) as f:
        f.write("int main(void) {" * COUNT)
        path = f.name
    try:
        t0 = time.time()
        try:
            p = subprocess.run([BIN, "-fsyntax-only", path], stdout=subprocess.DEVNULL,
                               stderr=subprocess.DEVNULL, timeout=BOUND)
            print(f"completed rc={p.returncode} t={time.time()-t0:.2f}s depth={COUNT}")
            return 0
        except subprocess.TimeoutExpired:
            print(f"TIMEOUT >{BOUND}s depth={COUNT}")
            return 0
    finally:
        os.unlink(path)


if __name__ == "__main__":
    sys.exit(main())
