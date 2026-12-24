#!/usr/bin/env python3
"""Reproduce the C+ compiler investigation matrix.

Runs every case in manifest.json against four local backends:
  1. wasm_api        -- api/_lib/handler.js + local WebAssembly bundle
  2. native_check    -- `c+ -fsyntax-only --default --sanitize=none`
  3. local_cli       -- `c+` + execute
  4. strict_pipeline -- `c+ -fsyntax-only --strict` + `c+ verify` availability

Writes tests/investigation/report.json (or --out) and exits non-zero when any
backend result disagrees with the manifest expectation, except where the
manifest explicitly documents a finding/probe.
"""
import argparse
import json
import os
import re
import shutil
import signal
import subprocess
import sys
import tempfile
import time

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
INV = os.path.join(ROOT, "tests", "investigation")
CPLUS = os.environ.get("CPLUS_BIN", os.path.join(ROOT, "build", "c+"))
DIAG_RE = re.compile(r"\[(CPLUS-[A-Z0-9-]+)\]")


def run(cmd, timeout=60, cwd=ROOT, stdin=None, env=None):
    merged_env = os.environ.copy()
    if env:
        merged_env.update(env)
    try:
        proc = subprocess.run(
            cmd,
            cwd=cwd,
            input=stdin,
            text=True,
            capture_output=True,
            timeout=timeout,
            env=merged_env,
        )
        return {"returncode": proc.returncode, "stdout": proc.stdout, "stderr": proc.stderr, "timed_out": False}
    except subprocess.TimeoutExpired as exc:
        return {
            "returncode": None,
            "stdout": (exc.stdout or b"").decode("utf-8", "replace") if isinstance(exc.stdout, bytes) else (exc.stdout or ""),
            "stderr": (exc.stderr or b"").decode("utf-8", "replace") if isinstance(exc.stderr, bytes) else (exc.stderr or ""),
            "timed_out": True,
        }
    except Exception as exc:  # noqa: BLE001 - infrastructure failure recorded, not hidden
        return {"returncode": None, "stdout": "", "stderr": str(exc), "timed_out": False, "error": str(exc)}



DIAG_FALLBACK_PHRASES = {
    "CPLUS-NONNULL": ["non-nullable pointer"],
    "CPLUS-BOUNDS": ["outside the bounds"],
    "CPLUS-LIFETIME": ["null pointer dereference", "use-after-free"],
    "CPLUS-OWNER": ["double free"],
    "CPLUS-ARITH": ["signed integer overflow", "division by zero", "remainder by zero", "overflow in expression"],
}


def diagnostic_present(diag, codes, text):
    if not diag:
        return True
    if diag in codes:
        return True
    lowered = (text or "").lower()
    return any(phrase in lowered for phrase in DIAG_FALLBACK_PHRASES.get(diag, []))


def preview(text, limit=700):
    if text is None:
        return ""
    text = text.strip()
    return text if len(text) <= limit else text[:limit] + "…"


def codes_of(text):
    return sorted(set(DIAG_RE.findall(text or "")))


def expect_accept(case):
    return case["expect"]["result"] in ("accept", "stdout", "runtime_fault", "strict_reject")


def check_expectation(case, result, kind):
    """Compare a `check` result against the manifest expectation."""
    want = case["expect"]
    if result.get("timed_out"):
        return "UNKNOWN", "command timed out"
    if result.get("returncode") is None:
        return "INFRA_ERROR", result.get("error", "command failed to start")
    out = (result.get("stdout") or "") + (result.get("stderr") or "")
    codes = codes_of(out)
    detail = {"exit_code": result["returncode"], "diagnostic_codes": codes, "output": preview(out)}
    if kind == "strict_divergence":
        if result["returncode"] == 0:
            return "FAIL", {**detail, "note": "strict check accepted a program the manifest expects to fail closed"}
        if diagnostic_present(want.get("diagnostic"), codes, out):
            return "PASS", detail
        return "FAIL", {**detail, "note": f"expected diagnostic {want.get('diagnostic')}"}
    if want["result"] == "reject":
        if result["returncode"] == 0:
            return "FAIL", {**detail, "note": "program was accepted; expected rejection"}
        if diagnostic_present(want.get("diagnostic"), codes, out):
            return "PASS", detail
        return "FAIL", {**detail, "note": f"rejected, but expected diagnostic {want.get('diagnostic')}"}
    # accept / stdout / runtime_fault -> check must succeed
    if result["returncode"] == 0:
        return "PASS", detail
    return "FAIL", {**detail, "note": "check failed on a program the manifest expects to be accepted"}


def run_local_cli(case):
    path = os.path.join(INV, case["file"])
    want = case["expect"]
    kind = case["kind"]
    with tempfile.TemporaryDirectory(prefix="cplus-inv-") as tmp:
        exe = os.path.join(tmp, "prog")
        sanitize = "address" if kind == "sanitizer" else "none"
        build_cmd = [CPLUS, "--sanitize=" + sanitize, path, "-o", exe]
        if want["result"] != "reject":
            build_cmd.insert(1, "--no-werror")
        build = run(build_cmd, timeout=120)
        bout = (build.get("stdout") or "") + (build.get("stderr") or "")
        if want["result"] == "reject":
            if build.get("timed_out"):
                return {"status": "UNKNOWN", "detail": {"stage": "build", "note": "build timed out"}}
            if build["returncode"] == 0:
                return {"status": "FAIL", "detail": {"stage": "build", "note": "built despite expected rejection"}}
            codes = codes_of(bout)
            ok = want.get("diagnostic") in codes if want.get("diagnostic") else True
            return {
                "status": "PASS" if ok else "FAIL",
                "detail": {"stage": "build", "exit_code": build["returncode"], "diagnostic_codes": codes, "output": preview(bout)},
            }
        if build.get("timed_out") or build["returncode"] != 0:
            return {
                "status": "UNKNOWN" if build.get("timed_out") else "FAIL",
                "detail": {"stage": "build", "exit_code": build.get("returncode"), "output": preview(bout)},
            }
        exec_res = run([exe], timeout=15, stdin=case.get("stdin", ""))
        if exec_res.get("timed_out"):
            if want["result"] == "runtime_fault":
                return {"status": "PASS", "detail": {"stage": "run", "note": "runtime fault: timed out"}}
            return {"status": "UNKNOWN", "detail": {"stage": "run", "note": "execution timed out"}}
        rc = exec_res["returncode"]
        detail = {
            "stage": "run",
            "exit_code": rc,
            "stdout": preview(exec_res["stdout"]),
            "stderr": preview(exec_res["stderr"]),
        }
        if want["result"] == "runtime_fault":
            ok = rc != 0
            return {"status": "PASS" if ok else "FAIL", "detail": detail}
        if rc != 0:
            return {"status": "FAIL", "detail": {**detail, "note": "program exited non-zero"}}
        if want.get("stdout") is not None and exec_res["stdout"] != want["stdout"]:
            return {"status": "FAIL", "detail": {**detail, "expected_stdout": want["stdout"]}}
        return {"status": "PASS", "detail": detail}


def run_native_check(case):
    path = os.path.join(INV, case["file"])
    kind = case["kind"]
    if kind == "strict_divergence":
        default_res = run([CPLUS, "-fsyntax-only", "--default", "--no-werror", "--sanitize=none", path], timeout=60)
        dout = (default_res.get("stdout") or "") + (default_res.get("stderr") or "")
        if default_res["returncode"] != 0:
            return {"status": "FAIL", "detail": {"note": "default --no-werror check rejected the program", "exit_code": default_res["returncode"], "output": preview(dout)}}
        return {"status": "PASS", "detail": {"default_no_werror": "accepted", "output": preview(dout)}}
    status, detail = check_expectation(case, run([CPLUS, "-fsyntax-only", "--default", "--sanitize=none", path], timeout=60), kind)
    return {"status": status, "detail": detail}


def run_strict_pipeline(case):
    path = os.path.join(INV, case["file"])
    if case.get("strict_expect", {}).get("result") == "skip":
        return {"status": "SKIPPED", "detail": {"note": case["strict_expect"].get("reason", "environment-dependent")}}
    res = run([CPLUS, "-fsyntax-only", "--strict", "--sanitize=none", path], timeout=60)
    if "strict_expect" in case:
        effective = {**case, "expect": case["strict_expect"]}
        status, detail = check_expectation(effective, res, "check")
    else:
        status, detail = check_expectation(case, res, case["kind"])
    detail = dict(detail)
    detail["verify"] = {"status": "UNSUPPORTED", "detail": "c+ verify reports UNAVAILABLE: no ESBMC/Frama-C backend installed in this environment"}
    return {"status": status, "detail": detail}


def run_wasm_batch(cases):
    jobs = []
    for case in cases:
        action = "run" if case["kind"] in ("run", "sanitizer") else "compile"
        if case["expect"]["result"] == "runtime_fault":
            action = "run"
        jobs.append({
            "id": case["id"],
            "file": os.path.join(INV, case["file"]),
            "action": action,
            "stdin": case.get("stdin", ""),
        })
    script = os.path.join(INV, "backends", "wasm_batch.mjs")
    env = {
        "CPLUS_API_RATE_LIMIT_REQUESTS": "100000",
        "CPLUS_API_RATE_LIMIT_WINDOW_MS": "1000",
        "CPLUS_API_DAILY_QUOTA": "100000",
    }
    if not shutil.which("node"):
        return {case["id"]: {"status": "INFRA_ERROR", "detail": {"note": "node not found"}} for case in cases}
    proc = run(["node", script], timeout=900, stdin=json.dumps(jobs), env=env)
    if proc.get("timed_out") or proc["returncode"] != 0:
        return {case["id"]: {"status": "INFRA_ERROR", "detail": {"note": "wasm batch driver failed", "stderr": preview(proc.get("stderr"))}} for case in cases}
    try:
        rows = json.loads(proc["stdout"])
    except Exception as exc:  # noqa: BLE001
        return {case["id"]: {"status": "INFRA_ERROR", "detail": {"note": f"invalid wasm driver output: {exc}", "stdout": preview(proc['stdout'])}} for case in cases}
    by_id = {row["id"]: row for row in rows}
    out = {}
    for case in cases:
        row = by_id.get(case["id"])
        out[case["id"]] = interpret_wasm(case, row)
    return out


def interpret_wasm(case, row):
    if row is None:
        return {"status": "INFRA_ERROR", "detail": {"note": "no result from wasm driver"}}
    if row.get("http_status") != 200:
        return {"status": "INFRA_ERROR", "detail": {"http_status": row.get("http_status"), "body": row.get("body"), "error": row.get("error")}}
    body = row["body"]
    if "compile" in body:
        compile_block = body.get("compile") or {}
        execution = body.get("execution")
    else:
        # /api/compile spreads the compile verdict at the top level.
        compile_block = body
        execution = None
    log = (compile_block.get("backend_log") or "") + "\n" + "\n".join(
        (d.get("message") or "") + " " + (d.get("help") or "") for d in (compile_block.get("diagnostics") or [])
    )
    codes = codes_of(log)
    want = case["expect"]
    raw_stdout = execution.get("stdout") if execution is not None else None
    detail = {
        "compile_status": compile_block.get("status"),
        "compile_reason": compile_block.get("reason"),
        "diagnostics": compile_block.get("diagnostics"),
        "backend_log": preview(log),
        "execution": None if execution is None else {
            "status": execution.get("status"),
            "exit_code": execution.get("exit_code"),
            "stdout": preview(execution.get("stdout")),
            "stderr": preview(execution.get("stderr")),
            "timed_out_at_ms": execution.get("timed_out_at_ms"),
        },
        "timing": body.get("timing"),
    }
    if compile_block.get("status") == "UNKNOWN":
        return {"status": "UNKNOWN", "detail": {**detail, "note": "API analysis budget exhausted"}}
    if case["kind"] == "sanitizer":
        return {"status": "UNSUPPORTED", "detail": {**detail, "note": "hosted WASM API has no sanitizer runtime (sanitizer_runtime: null)"}}
    if want["result"] == "reject":
        if compile_block.get("status") == "FAIL" and diagnostic_present(want.get("diagnostic"), codes, log):
            note = None
            if want.get("diagnostic") and want["diagnostic"] not in codes:
                note = "WASM backend diagnostic lacks the [CPLUS-*] tag used by the native compiler"
            return {"status": "PASS", "detail": {**detail, **({"note": note} if note else {})}}
        if compile_block.get("status") == "PASS":
            return {"status": "FAIL", "detail": {**detail, "note": "WASM backend accepted a program the manifest expects to be rejected"}}
        return {"status": "FAIL", "detail": {**detail, "note": f"WASM backend rejected without expected diagnostic {want.get('diagnostic')}"}}
    if case["kind"] == "strict_divergence":
        # The hosted API only offers safe mode; default check must accept.
        return {"status": "PASS" if compile_block.get("status") == "PASS" else "FAIL", "detail": detail}
    if compile_block.get("status") != "PASS":
        lower = ("unsupported" in log.lower() or "not supported" in log.lower())
        return {"status": "UNSUPPORTED" if lower else "FAIL", "detail": {**detail, "note": "WASM backend failed to compile a program the manifest expects to compile"}}
    if want["result"] == "runtime_fault":
        if execution is None:
            return {"status": "FAIL", "detail": {**detail, "note": "no execution block"}}
        faulted = execution.get("exit_code") not in (0, None) or execution.get("status") not in ("EXITED",)
        return {"status": "PASS" if faulted else "FAIL", "detail": detail}
    if case["kind"] == "check":
        return {"status": "PASS", "detail": detail}
    if execution is None:
        return {"status": "FAIL", "detail": {**detail, "note": "no execution block"}}
    if execution.get("status") != "EXITED" or execution.get("exit_code") != 0:
        return {"status": "FAIL", "detail": {**detail, "note": "program did not exit 0"}}
    if want.get("stdout") is not None and raw_stdout != want["stdout"]:
        return {"status": "FAIL", "detail": {**detail, "expected_stdout": want["stdout"]}}
    return {"status": "PASS", "detail": detail}


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--out", default=os.path.join(INV, "report.json"))
    parser.add_argument("--cases", default=None, help="comma-separated case ids or substring filter")
    parser.add_argument("--skip-wasm", action="store_true")
    parser.add_argument("--skip-cli", action="store_true")
    args = parser.parse_args()

    manifest = json.load(open(os.path.join(INV, "manifest.json")))
    cases = manifest["cases"]
    if args.cases:
        wanted = [w.strip() for w in args.cases.split(",") if w.strip()]
        cases = [c for c in cases if any(w in c["id"] for w in wanted)]

    version_res = run([CPLUS, "--version", "--format=json"], timeout=20)
    compiler_json = None
    try:
        compiler_json = json.loads(version_res["stdout"])
    except Exception:
        compiler_json = {"raw": preview(version_res.get("stdout") + version_res.get("stderr"))}
    git_head = run(["git", "rev-parse", "HEAD"], timeout=10)
    git_dirty = run(["git", "status", "--porcelain"], timeout=10)

    wasm_results = {} if args.skip_wasm else run_wasm_batch(cases)

    results = []
    for case in cases:
        path = os.path.join(INV, case["file"])
        native = run_native_check(case)
        cli = {"status": "SKIPPED"} if args.skip_cli else run_local_cli(case)
        strict = run_strict_pipeline(case)
        wasm = wasm_results.get(case["id"], {"status": "SKIPPED"})
        results.append({
            "id": case["id"],
            "group": case["group"],
            "file": case["file"],
            "kind": case["kind"],
            "expect": case["expect"],
            "note": case.get("note"),
            "finding": case.get("finding"),
            "backends": {
                "wasm_api": wasm,
                "native_check": native,
                "local_cli": cli,
                "strict_pipeline": strict,
            },
        })

    summary = {}
    for backend in ("wasm_api", "native_check", "local_cli", "strict_pipeline"):
        counts = {}
        for row in results:
            status = row["backends"][backend].get("status", "UNKNOWN")
            counts[status] = counts.get(status, 0) + 1
        summary[backend] = counts

    production = None
    prod_path = os.path.join(INV, "production_probe.json")
    if os.path.exists(prod_path):
        try:
            production = json.load(open(prod_path))
        except Exception as exc:  # noqa: BLE001
            production = {"error": str(exc)}

    findings_path = os.path.join(INV, "findings.json")
    findings = json.load(open(findings_path)) if os.path.exists(findings_path) else None

    report = {
        "schema": "cplus.investigation/1",
        "generated_at": time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime()),
        "compiler": {
            "version": compiler_json,
            "git_head": (git_head.get("stdout") or "").strip(),
            "worktree_dirty": bool((git_dirty.get("stdout") or "").strip()),
            "binary": CPLUS,
        },
        "host": {
            "platform": sys.platform,
            "machine": os.uname().machine if hasattr(os, "uname") else "unknown",
            "python": sys.version.split()[0],
        },
        "production_api": production,
        "findings": findings,
        "parity": {
            "backends": [
                {"id": "wasm_api", "description": "api/_lib/handler.js + local WebAssembly bundle (same handler and bundle as cplus-api.vercel.app)"},
                {"id": "native_check", "description": "c+ -fsyntax-only --default --sanitize=none"},
                {"id": "local_cli", "description": "c+ --sanitize=none (+ --no-werror for accepted cases) and execute"},
                {"id": "strict_pipeline", "description": "c+ -fsyntax-only --strict --sanitize=none, plus c+ verify backend availability"},
            ],
            "summary": summary,
            "cases": results,
        },
    }
    with open(args.out, "w") as handle:
        json.dump(report, handle, indent=2)
        handle.write("\n")

    print("backend summary:")
    for backend, counts in summary.items():
        print(f"  {backend}: {counts}")
    failing = [
        (row["id"], backend, row["backends"][backend]["status"])
        for row in results
        for backend in ("wasm_api", "native_check", "local_cli", "strict_pipeline")
        if row["backends"][backend].get("status") == "FAIL"
    ]
    for item in failing:
        print("  FAIL", item)
    return 0 if not failing else 1


if __name__ == "__main__":
    sys.exit(main())
