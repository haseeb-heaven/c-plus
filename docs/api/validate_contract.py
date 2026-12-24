#!/usr/bin/env python3
"""Structural checks for docs/api/openapi.yaml.

Dependency-free except for PyYAML. This is deliberately not a full OpenAPI
validator: `openapi-spec-validator` (optional, see docs/api/README.md) owns
specification conformance. This script encodes the invariants that this
particular contract must not drift away from, so CI can fail on a semantic
regression even when the document is still valid OpenAPI.

Exit code 0 means every check passed; 1 means a check failed.
"""

from __future__ import annotations

import sys
from pathlib import Path

try:
    import yaml
except ImportError:  # pragma: no cover - environment problem, not a contract problem
    sys.exit("error: PyYAML is required (pip install pyyaml)")

DOC = Path(__file__).resolve().parent / "openapi.yaml"

REQUIRED_PATHS = {
    "/v1/version",
    "/v1/health",
    "/v1/check",
    "/v1/compile",
    "/v1/run",
    "/v1/artifacts/{artifact_id}",
}

# The four-way verdict this contract exists to protect.
REQUIRED_OUTCOMES = {"PASS", "FAIL", "UNSUPPORTED", "UNKNOWN"}

# Requests must be closed objects: an unknown field is a contract violation,
# not something to ignore.
CLOSED_REQUEST_SCHEMAS = {"CheckRequest", "CompileRequest", "RunRequest", "CompileOptions", "SourceUnit", "Limits"}

# Analysis endpoints must be able to answer without a transport error.
ANALYSIS_OPERATIONS = {"checkSource", "compileSource", "runSource"}

failures: list[str] = []
notes: list[str] = []


def fail(msg: str) -> None:
    failures.append(msg)


def collect_refs(node, out: list[str]) -> None:
    if isinstance(node, dict):
        for key, value in node.items():
            if key == "$ref" and isinstance(value, str):
                out.append(value)
            else:
                collect_refs(value, out)
    elif isinstance(node, list):
        for item in node:
            collect_refs(item, out)


def resolve(doc: dict, ref: str):
    if not ref.startswith("#/"):
        raise KeyError(f"only local refs are supported, got {ref!r}")
    node = doc
    for part in ref[2:].split("/"):
        node = node[part]
    return node


def check_examples(spec: dict) -> None:
    """Validate every response example against its schema, when jsonschema is available.

    Examples are what reviewers and client authors read first, so drift between
    an example and its schema is a real contract bug. `jsonschema` is optional:
    without it this check is skipped and reported as such.
    """
    try:
        from jsonschema import Draft202012Validator
        from referencing import Registry, Resource
        from referencing.jsonschema import DRAFT202012
    except ImportError:
        notes.append("example conformance skipped (jsonschema not installed)")
        return

    registry = Registry().with_resource(
        "urn:cplus:spec", Resource.from_contents(spec, default_specification=DRAFT202012)
    )
    pairs = [
        ("#/components/schemas/CheckResult", "CheckPass"),
        ("#/components/schemas/CheckResult", "CheckFail"),
        ("#/components/schemas/CheckResult", "CheckWarningPass"),
        ("#/components/schemas/CompileResult", "CompilePass"),
        ("#/components/schemas/CompileResult", "CompileUnsupported"),
        ("#/components/schemas/RunResult", "RunTimeout"),
        ("#/components/schemas/RunResult", "RunNativeDisabled"),
        ("#/components/schemas/VersionInfo", "Version"),
        ("#/components/schemas/Problem", "ProblemUnprocessable"),
        ("#/components/schemas/Problem", "ProblemUnprocessableWarnings"),
    ]
    examples = ((spec.get("components") or {}).get("examples") or {})
    conformed = 0
    for pointer, name in pairs:
        body = (examples.get(name) or {}).get("value")
        if body is None:
            fail(f"missing example {name}")
            continue
        validator = Draft202012Validator({"$ref": "urn:cplus:spec" + pointer}, registry=registry)
        errors = sorted(validator.iter_errors(body), key=lambda e: list(e.path))
        if errors:
            for err in errors[:3]:
                fail(f"example {name} violates {pointer.split('/')[-1]} at /{'/'.join(map(str, err.path))}: {err.message[:140]}")
        else:
            conformed += 1
    notes.append(f"{conformed}/{len(pairs)} examples conform to their schemas")


def main() -> int:
    spec = yaml.safe_load(DOC.read_text(encoding="utf-8"))

    version = str(spec.get("openapi", ""))
    if not version.startswith("3.1"):
        fail(f"openapi version must be 3.1.x, found {version!r}")
    else:
        notes.append(f"openapi {version}")

    paths = spec.get("paths") or {}
    missing = REQUIRED_PATHS - set(paths)
    if missing:
        fail(f"missing required paths: {sorted(missing)}")

    # --- operations -------------------------------------------------------
    operation_ids: dict[str, str] = {}
    for path, item in paths.items():
        for method, op in item.items():
            if method not in {"get", "post", "put", "patch", "delete"}:
                continue
            where = f"{method.upper()} {path}"
            op_id = op.get("operationId")
            if not op_id:
                fail(f"{where} has no operationId")
                continue
            if op_id in operation_ids:
                fail(f"duplicate operationId {op_id!r} ({where} and {operation_ids[op_id]})")
            operation_ids[op_id] = where
            if not op.get("summary"):
                fail(f"{where} has no summary")
            if not op.get("tags"):
                fail(f"{where} has no tag")
            responses = op.get("responses") or {}
            if "200" not in responses:
                fail(f"{where} has no 200 response")
            codes = set(responses)
            if op_id in ANALYSIS_OPERATIONS:
                if not any(c.startswith("4") for c in codes):
                    fail(f"{where} declares no 4xx response")
                if not any(c.startswith("5") for c in codes):
                    fail(f"{where} declares no 5xx response")
                # The verdict must never be carried by the HTTP status.
                content = (responses.get("200") or {}).get("content") or {}
                if "application/problem+json" in content:
                    fail(f"{where} returns problem+json on 200; outcomes belong in the body")
    notes.append(f"{len(operation_ids)} operations")

    # --- refs -------------------------------------------------------------
    refs: list[str] = []
    collect_refs(spec, refs)
    unresolved = sorted({r for r in refs if not r.startswith("#/components/")})
    if unresolved:
        fail(f"non-local $ref targets: {unresolved}")
    for ref in sorted(set(refs)):
        if not ref.startswith("#/components/"):
            continue
        try:
            resolve(spec, ref)
        except (KeyError, TypeError):
            fail(f"dangling $ref {ref}")
    notes.append(f"{len(set(refs))} unique refs")

    # --- schemas ----------------------------------------------------------
    schemas = ((spec.get("components") or {}).get("schemas") or {})
    outcome = schemas.get("OutcomeStatus") or {}
    if set(outcome.get("enum") or []) != REQUIRED_OUTCOMES:
        fail(f"OutcomeStatus enum must be exactly {sorted(REQUIRED_OUTCOMES)}, found {outcome.get('enum')}")
    else:
        notes.append("OutcomeStatus keeps the four verdicts")

    for name in CLOSED_REQUEST_SCHEMAS:
        schema = schemas.get(name)
        if not schema:
            fail(f"missing schema {name}")
        elif schema.get("additionalProperties") is not False:
            fail(f"request schema {name} must set additionalProperties: false")

    execution = schemas.get("ExecutionStatus") or {}
    execution_values = set(execution.get("enum") or [])
    for required in {"EXITED", "SIGNALED", "TIMEOUT", "RESOURCE_EXCEEDED", "NOT_RUN"}:
        if required not in execution_values:
            fail(f"ExecutionStatus must keep {required}")
    if execution_values:
        notes.append(f"ExecutionStatus distinguishes {len(execution_values)} termination modes")

    # A raw flag/path escape hatch must never appear in the request surface.
    forbidden_fields = {"flags", "args_extra", "command", "compiler_flags", "output_path", "include_dirs", "cwd", "env"}
    for name in CLOSED_REQUEST_SCHEMAS:
        props = (schemas.get(name) or {}).get("properties") or {}
        leaked = forbidden_fields & set(props)
        if leaked:
            fail(f"request schema {name} exposes a raw escape hatch: {sorted(leaked)}")

    # The error model must be RFC 9457 shaped and carry a request id.
    problem = schemas.get("Problem") or {}
    for field in ("type", "title", "status", "request_id"):
        if field not in (problem.get("required") or []):
            fail(f"Problem must require {field!r}")
    if problem.get("additionalProperties") is False:
        fail("Problem must allow extension members (RFC 9457)")
    notes.append("Problem follows RFC 9457 with a request id")

    # Security: bearer auth defined, meta endpoints open.
    schemes = ((spec.get("components") or {}).get("securitySchemes") or {})
    if "bearerAuth" not in schemes:
        fail("components.securitySchemes.bearerAuth is required")
    for path in ("/v1/version", "/v1/health"):
        op = (paths.get(path) or {}).get("get") or {}
        if op.get("security") != []:
            fail(f"GET {path} must be unauthenticated (security: [])")

    # Native execution must stay disabled in the contract's own capability report.
    example = (((spec.get("components") or {}).get("examples") or {}).get("Version") or {}).get("value") or {}
    native = (((example.get("capabilities") or {}).get("execution") or {}).get("native"))
    if native not in {"disabled", "bounded_child_process", "sandboxed"}:
        fail(f"Version example must state execution.native explicitly, found {native!r}")
    elif native != "disabled":
        notes.append("WARNING: Version example advertises sandboxed native execution")
    else:
        notes.append("Version example states native execution is disabled")

    check_examples(spec)

    # --- report -----------------------------------------------------------
    for note in notes:
        print(f"ok   {note}")
    if failures:
        print()
        for msg in failures:
            print(f"FAIL {msg}")
        print(f"\n{len(failures)} contract invariant(s) violated")
        return 1
    print(f"\nAll contract invariants hold ({DOC.relative_to(DOC.parents[2])})")
    return 0


if __name__ == "__main__":
    sys.exit(main())
