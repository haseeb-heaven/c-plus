#!/usr/bin/env python3
"""Gate enforcement for the issue #252 C/C++/C+ interoperability lab.

The lab itself (tests/abi/issue252_interop/run.sh) compiles four real
translation units with clang, clang++ and c+ --strict, links them into one
executable and audits symbols and FFI rejection.  This checker verifies its
fresh machine-readable transcript: every property section must be present with
its expected number of passing checks, no check may fail, the negative FFI
cases must show real nonzero compiler exit codes with the exact C+ diagnostic,
and the safe boundary case must be accepted.

It never skips a check, never suppresses a diagnostic and does not modify any
lab artifact.  Any missing section or unexpected failure fails the whole gate.
"""

from __future__ import annotations

import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parents[3]
LAB = ROOT / "tests/abi/issue252_interop"
LOG = LAB / "artifacts/results.log"
DRIVER_STDERR = LAB / "artifacts/driver.stderr"

# Section -> minimum number of PASS records required in the transcript.
# Counts are taken from the lab's own run; lowering them means removing checks.
MIN_CHECKS = {
    "build_and_run": 7,       # 3 compilers + driver + link + run + summary
    "layout_parity": 9,       # C/C++/C+ struct layout + by-value convention
    "mixed_tu": 3,            # C -> C++ -> C+ -> C chain and clean driver run
    "symbol_preservation": 17,  # exact unmangled exports, genuine C++ symbol
    "ffi_rejection": 3,       # two rejections + one accepted safe boundary
}
REQUIRED_COMMANDS = (
    "C_compile", "CXX_compile", "CPLUS_compile", "DRIVER_compile",
    "mixed_TU_link", "driver_run",
)
REQUIRED_DIAGNOSTICS = {
    "ffi_neg_pointer_subscript": "[CPLUS-FFI] pointer parameter",
    "ffi_neg_format_string": "[CPLUS-FFI] format string is not a string literal",
}
RESULT = re.compile(r"^RESULT: issue252_interop: (\d+) passed, (\d+) failed$",
                    re.MULTILINE)
RC = re.compile(r"^RC\[([A-Za-z0-9_]+)\]=(\d+)$", re.MULTILINE)


def main() -> int:
    if not LOG.is_file():
        print("ISSUE252_INTEROP_GATE: FAIL (no lab transcript: %s)" % LOG)
        return 1
    text = LOG.read_text()
    lines = text.splitlines()
    errors: list[str] = []

    result = RESULT.search(text)
    if result is None:
        errors.append("missing final RESULT line")
    else:
        passed, failed = int(result.group(1)), int(result.group(2))
        if failed != 0:
            errors.append("lab reported %d failed checks" % failed)
        if passed < sum(MIN_CHECKS.values()):
            errors.append("lab reported only %d passed checks" % passed)

    failures = [line for line in lines if line.startswith("FAIL ")]
    if failures:
        errors.append("%d FAIL records in transcript: %s" %
                      (len(failures), failures[0]))

    sections: dict[str, int] = {}
    current: str | None = None
    for line in lines:
        if line.startswith("SECTION "):
            current = line.split(maxsplit=1)[1]
            sections[current] = 0
        elif line.startswith("PASS ") and current is not None:
            sections[current] += 1
    for name, minimum in MIN_CHECKS.items():
        got = sections.get(name, 0)
        if got < minimum:
            errors.append("section %s: %d PASS records (need >= %d)" %
                          (name, got, minimum))

    for command in REQUIRED_COMMANDS:
        if ("CMD[%s]" % command) not in text:
            errors.append("missing command record CMD[%s]" % command)

    rcs = {name: int(value) for name, value in RC.findall(text)}
    for label, needle in REQUIRED_DIAGNOSTICS.items():
        if rcs.get(label, 0) == 0:
            errors.append("%s did not fail (rc=%s)" % (label, rcs.get(label)))
        if ("DIAG[%s]" % label) not in text or needle not in text:
            errors.append("%s is missing diagnostic '%s'" % (label, needle))
    if rcs.get("ffi_pos_safe_boundary") != 0:
        errors.append("safe FFI boundary was rejected (rc=%s)" %
                      rcs.get("ffi_pos_safe_boundary"))

    if "issue252_interop: 15/15 checks match" not in text:
        errors.append("mixed-TU driver summary not present in transcript")
    if DRIVER_STDERR.is_file() and DRIVER_STDERR.stat().st_size != 0:
        errors.append("mixed-TU driver wrote to stderr")

    if errors:
        print("ISSUE252_INTEROP_GATE: FAIL (%d)" % len(errors))
        for error in errors:
            print("  FAIL", error)
        return 1
    total = sum(sections.values())
    print("ISSUE252_INTEROP_GATE: PASS (%d checks in %d sections, %s)" %
          (total, len(sections), ", ".join("%s=%d" % (k, sections[k])
                                           for k in MIN_CHECKS)))
    return 0


if __name__ == "__main__":
    sys.exit(main())
