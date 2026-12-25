#!/usr/bin/env python3
"""Verification negative-fixture audit (issue #441, Phase 3.2).

Confirms that every property in tests/verification/properties.json has an
intentional negative fixture in the manifests, that the fixture file exists,
and that each manifest uses only the distinct documented status vocabulary.
This is a static completeness check; it does not claim a verifier ran. The
actual backend verdicts are produced by verification-esbmc / verification-frama-c
and reported separately (UNAVAILABLE when the tool is absent).
"""
import json
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, "..", ".."))
VER = os.path.join(ROOT, "tests", "verification")
ALLOWED = {"verified", "falsified", "rejected", "unsupported"}


def read_manifest(path):
    rows = {}
    for line in open(path, encoding="utf-8"):
        s = line.strip()
        if not s or s.startswith("#"):
            continue
        cols = s.split()
        if len(cols) >= 3:
            rows[(cols[0], cols[1])] = cols[2]
    return rows


def main():
    with open(os.path.join(VER, "properties.json"), encoding="utf-8") as f:
        props = json.load(f)["properties"]
    manifests = {
        "esbmc": read_manifest(os.path.join(VER, "cases", "manifest.txt")),
        "frama-c": read_manifest(os.path.join(VER, "framac_manifest.txt")),
    }
    failures = []
    for name, rows in manifests.items():
        for key, status in rows.items():
            if status not in ALLOWED:
                failures.append("%s manifest: %s has unknown status %r" % (name, key, status))
    for p in props:
        key = (p["case"], p["mode"])
        if not os.path.isfile(os.path.join(VER, "cases", p["case"])):
            failures.append("%s: fixture file %s is missing" % (p["property"], p["case"]))
        found = False
        for name, rows in manifests.items():
            if key in rows:
                found = True
                if rows[key] != p["expected"]:
                    failures.append("%s: %s manifest expects %s for %s, property requires %s"
                                    % (p["property"], name, rows[key], key, p["expected"]))
        if not found:
            failures.append("%s: no manifest row for %s" % (p["property"], key))

    mapped = {(p["case"], p["mode"]) for p in props}
    for name, rows in manifests.items():
        for key, status in rows.items():
            if status == "falsified" and key not in mapped:
                failures.append("%s manifest: falsified row %s is not mapped to a property" % (name, key))

    for f in failures:
        print("FAIL: " + f)
    print("verification fixtures: %d properties, %d esbmc rows, %d frama-c rows"
          % (len(props), len(manifests["esbmc"]), len(manifests["frama-c"])))
    if failures:
        print("verification negative-fixture audit: FAIL (%d)" % len(failures))
        return 1
    print("verification negative-fixture audit: PASS (static completeness only)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
