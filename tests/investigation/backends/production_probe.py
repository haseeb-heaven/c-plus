#!/usr/bin/env python3
"""Polite production probe for https://cplus-api.vercel.app.

Sends a handful of requests (within the documented 10/60 s per-IP rate limit and
100/day quota) and records status, timing and diagnostics in
tests/investigation/production_probe.json. Run manually; not part of the local
test suite.
"""
import json
import os
import time
import urllib.request

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", "..", ".."))
INV = os.path.join(ROOT, "tests", "investigation")
BASE = "https://cplus-api.vercel.app"

PROBES = [
    {"id": "version", "method": "GET", "path": "/api/version"},
    {"id": "lcs_run", "method": "POST", "path": "/api/run", "file": "cases/findings/lcs.cp", "stdin": "AGGTAB GXTXAYB\n"},
    {"id": "lcs_compile", "method": "POST", "path": "/api/compile", "file": "cases/findings/lcs.cp"},
    {"id": "linked_list_nonnull_reject_compile", "method": "POST", "path": "/api/compile", "file": "cases/findings/linked_list_nonnull_reject.cp"},
    {"id": "null_deref_compile", "method": "POST", "path": "/api/compile", "file": "cases/safety/null_deref.cp"},
]


def call(probe):
    url = BASE + probe["path"]
    started = time.time()
    if probe["method"] == "GET":
        req = urllib.request.Request(url, method="GET")
        payload = None
    else:
        source = open(os.path.join(INV, probe["file"]), encoding="utf-8").read()
        payload = json.dumps({
            "source": {"content": source, "filename": "main.cp"},
            "stdin": probe.get("stdin", ""),
        }).encode()
        req = urllib.request.Request(
            url,
            data=payload,
            method="POST",
            headers={"content-type": "application/json", "content-length": str(len(payload))},
        )
    try:
        with urllib.request.urlopen(req, timeout=70) as response:
            body = response.read().decode("utf-8", "replace")
            status = response.status
            headers = dict(response.headers)
    except Exception as exc:  # noqa: BLE001 - recorded as infrastructure error
        return {"id": probe["id"], "error": str(exc), "elapsed_s": round(time.time() - started, 2)}
    record = {
        "id": probe["id"],
        "method": probe["method"],
        "path": probe["path"],
        "file": probe.get("file"),
        "http_status": status,
        "elapsed_s": round(time.time() - started, 2),
        "headers": {k: v for k, v in headers.items() if k.lower().startswith(("x-ratelimit", "retry-after", "content-type"))},
    }
    try:
        parsed = json.loads(body)
        if probe["path"] == "/api/run":
            record["result"] = {
                "compile": parsed.get("compile"),
                "execution": parsed.get("execution"),
                "timing": parsed.get("timing"),
            }
        elif probe["path"] == "/api/compile":
            record["result"] = {
                "status": parsed.get("status"),
                "reason": parsed.get("reason"),
                "diagnostics": parsed.get("diagnostics"),
                "backend_log": parsed.get("backend_log"),
                "safety": parsed.get("safety"),
                "toolchain": parsed.get("toolchain"),
                "timing": parsed.get("timing"),
            }
        else:
            record["result"] = parsed
    except Exception:
        record["raw"] = body[:1000]
    return record


def main():
    results = []
    for probe in PROBES:
        results.append(call(probe))
        time.sleep(2)
    out = {
        "schema": "cplus.investigation.production/1",
        "base_url": BASE,
        "generated_at": time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime()),
        "note": "Manual, low-volume probe; documented rate limit is 10 requests per 60 s per IP and 100 per UTC day.",
        "probes": results,
    }
    path = os.path.join(INV, "production_probe.json")
    open(path, "w").write(json.dumps(out, indent=2) + "\n")
    print(f"wrote {path} ({len(results)} probes)")


if __name__ == "__main__":
    main()
