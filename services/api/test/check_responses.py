#!/usr/bin/env python3
"""Validate captured service responses against docs/api/openapi.yaml.

`node --test test/` writes every response it asserts on into test/.out/ with a
manifest naming the schema each one must satisfy. This script is the second half
of the contract check: it proves the running service produces bodies the
published contract accepts, not merely bodies the tests happen to like.

Requires PyYAML and jsonschema (dev-only tools; the service itself has no
dependencies). Without jsonschema the check reports SKIP and exits 0.
"""

from __future__ import annotations

import json
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
CONTRACT = ROOT / "docs" / "api" / "openapi.yaml"


def main(argv: list[str]) -> int:
    out_dir = Path(argv[1]) if len(argv) > 1 else Path(__file__).resolve().parent / ".out"
    manifest_path = out_dir / "manifest.json"
    if not manifest_path.exists():
        print(f"FAIL no manifest at {manifest_path}; run `node --test test/` first")
        return 1

    try:
        import yaml
        from jsonschema import Draft202012Validator
        from referencing import Registry, Resource
        from referencing.jsonschema import DRAFT202012
    except ImportError as error:
        print(f"SKIP contract check needs PyYAML + jsonschema: {error}")
        return 0

    spec = yaml.safe_load(CONTRACT.read_text(encoding="utf-8"))
    registry = Registry().with_resource(
        "urn:cplus:spec", Resource.from_contents(spec, default_specification=DRAFT202012)
    )

    manifest = json.loads(manifest_path.read_text(encoding="utf-8"))
    failures = 0
    for entry in manifest:
        pointer = f"#/components/schemas/{entry['schema']}"
        validator = Draft202012Validator({"$ref": "urn:cplus:spec" + pointer}, registry=registry)
        errors = sorted(validator.iter_errors(entry["body"]), key=lambda e: list(e.path))
        if errors:
            failures += 1
            for error in errors[:4]:
                location = "/" + "/".join(str(part) for part in error.path)
                print(f"FAIL {entry['name']} ({entry['schema']}) at {location}: {error.message[:200]}")
        else:
            print(f"ok   {entry['name']} -> {entry['schema']} ({entry['status']})")

    total = len(manifest)
    if failures:
        print(f"\n{failures}/{total} captured responses violate the published contract")
        return 1
    print(f"\n{total}/{total} captured responses match docs/api/openapi.yaml")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
