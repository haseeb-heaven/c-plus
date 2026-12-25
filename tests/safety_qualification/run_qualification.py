#!/usr/bin/env python3
"""Fail-closed safety qualification gate runner (issue #441).

Runs the gates declared in gates.json (selected from change_impact.json using
the changed paths, or all gates), records every outcome with a distinct status
(PASS / FAIL / UNSUPPORTED / NOT_TESTED / UNAVAILABLE / INFRA_ERROR), writes a
machine-readable report plus a human summary, and exits non-zero unless every
selected required gate is PASS.

Rules that make the gate fail closed:
  * only exit code 0 is PASS; a gate that is missing a declared tool is
    UNAVAILABLE, an explicit unavailable/unsupported exit code is recorded as
    UNAVAILABLE/UNSUPPORTED, a timeout is FAIL, and a launch error is
    INFRA_ERROR;
  * UNAVAILABLE, UNSUPPORTED, NOT_TESTED and INFRA_ERROR never satisfy a
    required gate;
  * the report records the exact commands, exit codes, versions and logs.

Usage:
  python3 tests/safety_qualification/run_qualification.py [options]

Options:
  --all                      run every gate (default when no --only/--base)
  --base <git-ref>           select gates from `git diff <ref>...HEAD`
  --changed-files <file>     select gates from a newline-separated file list
  --only <g1,g2>             run only these gate ids
  --report-dir <dir>         output directory (default build/safety-qualification)
  --cplus <path>             compiler under test (default build/c+)
  --list                     list gates and change-impact mapping, do not run
  --env KEY=VALUE            override a gate environment variable (repeatable)
  --include-optional         also run gates marked required:false (default runs
                             only required gates for --all/--base)
"""

import argparse
import datetime
import fnmatch
import hashlib
import json
import os
import platform
import shutil
import subprocess
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, "..", ".."))

STATUSES = ("PASS", "FAIL", "UNSUPPORTED", "NOT_TESTED", "UNAVAILABLE", "INFRA_ERROR")


def load_json(path):
    with open(path, "r", encoding="utf-8") as f:
        return json.load(f)


def match_path(path, pattern):
    if pattern.endswith("/**"):
        return path == pattern[:-3] or path.startswith(pattern[:-3] + "/")
    if pattern.startswith("**/"):
        suffix = pattern[3:]
        return path == suffix or path.endswith("/" + suffix) or fnmatch.fnmatch(path, pattern)
    return fnmatch.fnmatch(path, pattern) or path == pattern


def select_gates(impact, gates, changed_files):
    gate_map = {g["id"]: g for g in gates}
    selected = set()
    matched_rules = {}
    all_ids = [g["id"] for g in gates]
    for path in changed_files:
        matched = []
        for pat in impact.get("shared_paths", []):
            if match_path(path, pat):
                selected.update(all_ids)
                matched.append("shared:" + pat)
        for rule in impact.get("rules", []):
            if any(match_path(path, p) for p in rule["paths"]):
                matched.append(rule["name"])
                for gid in rule["gates"]:
                    if gid == "__all__":
                        selected.update(all_ids)
                    elif gid in gate_map:
                        selected.add(gid)
        if not matched:
            for gid in impact.get("fallback_gates", []):
                if gid in gate_map:
                    selected.add(gid)
            matched.append("fallback")
        matched_rules[path] = matched
    ordered = [gid for gid in all_ids if gid in selected]
    return ordered, matched_rules


def sha256_file(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for chunk in iter(lambda: f.read(1 << 20), b""):
            h.update(chunk)
    return h.hexdigest()


def dir_digest(path):
    if not os.path.isdir(path):
        return None
    h = hashlib.sha256()
    count = 0
    for base, _, files in os.walk(path):
        for name in sorted(files):
            full = os.path.join(base, name)
            rel = os.path.relpath(full, path)
            h.update(rel.encode("utf-8"))
            h.update(b"\0")
            h.update(sha256_file(full).encode("ascii"))
            count += 1
    return {"sha256": h.hexdigest(), "files": count}


def tool_version(argv):
    try:
        p = subprocess.run(argv, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                           text=True, timeout=15)
        out = (p.stdout or "").strip().splitlines()
        return out[0] if out else None
    except Exception:
        return None


def collect_versions(cplus):
    tools = {
        "cplus": tool_version([cplus, "--version"]) if os.path.isfile(cplus) else None,
        "clang": tool_version(["clang", "--version"]),
        "llvm-config": tool_version(["llvm-config", "--version"]),
        "cmake": tool_version(["cmake", "--version"]),
        "ninja": tool_version(["ninja", "--version"]),
        "python3": tool_version(["python3", "--version"]),
        "node": tool_version(["node", "--version"]),
        "npm": tool_version(["npm", "--version"]),
        "rustc": tool_version(["rustc", "--version"]),
        "esbmc": tool_version([os.environ.get("ESBMC_BIN", "esbmc"), "--version"]),
        "frama-c": tool_version([os.environ.get("FRAMAC_BIN", "frama-c"), "-version"]),
    }
    return tools


def substitute(value, ctx):
    if isinstance(value, str):
        return value.replace("{cplus}", ctx["cplus"]).replace("{root}", ctx["root"]) \
                    .replace("{report_dir}", ctx["report_dir"])
    if isinstance(value, list):
        return [substitute(v, ctx) for v in value]
    if isinstance(value, dict):
        return {k: substitute(v, ctx) for k, v in value.items()}
    return value


def run_gate(gate, ctx, env_overrides):
    started = time.time()
    live = substitute(gate, ctx)
    log_dir = os.path.join(ctx["report_dir"], "logs")
    os.makedirs(log_dir, exist_ok=True)
    log_path = os.path.join(log_dir, gate["id"] + ".log")
    env = os.environ.copy()
    env.update({k: str(v) for k, v in live.get("env", {}).items()})
    env.update(env_overrides)
    record = {
        "id": gate["id"],
        "component": gate.get("component", ""),
        "description": gate.get("description", ""),
        "required": gate.get("required", True),
        "command": live["command"],
        "cwd": live.get("cwd", "."),
        "env": {k: live.get("env", {})[k] for k in sorted(live.get("env", {}))},
        "exit_code": None,
        "status": None,
        "duration_seconds": round(time.time() - started, 3),
        "log": os.path.relpath(log_path, ROOT),
        "reason": None,
    }

    missing = [t for t in gate.get("requires_tools", []) if shutil.which(t) is None]
    if missing:
        record["status"] = "UNAVAILABLE"
        record["reason"] = "missing tool(s): " + ", ".join(missing)
        with open(log_path, "w", encoding="utf-8") as f:
            f.write("UNAVAILABLE: missing tool(s): " + ", ".join(missing) + "\n")
        return record

    cwd = os.path.join(ROOT, record["cwd"]) if not os.path.isabs(record["cwd"]) else record["cwd"]
    try:
        proc = subprocess.run(live["command"], cwd=cwd, env=env,
                              stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                              text=True, timeout=gate.get("timeout", 600))
        output = proc.stdout or ""
        record["exit_code"] = proc.returncode
        with open(log_path, "w", encoding="utf-8") as f:
            f.write(output)
        rc = proc.returncode
        if rc == 0:
            record["status"] = "PASS"
        elif rc in gate.get("unavailable_exit_codes", []):
            record["status"] = "UNAVAILABLE"
            record["reason"] = "tool unavailable (exit %d)" % rc
        elif rc in gate.get("unsupported_exit_codes", []):
            record["status"] = "UNSUPPORTED"
            record["reason"] = "unsupported on this target (exit %d)" % rc
        else:
            record["status"] = "FAIL"
            record["reason"] = "exit %d" % rc
    except subprocess.TimeoutExpired as e:
        out = e.stdout.decode("utf-8", "replace") if isinstance(e.stdout, bytes) else (e.stdout or "")
        with open(log_path, "w", encoding="utf-8") as f:
            f.write(out)
            f.write("\nTIMEOUT after %ss\n" % gate.get("timeout", 600))
        record["status"] = "FAIL"
        record["reason"] = "timeout after %ss" % gate.get("timeout", 600)
    except OSError as e:
        with open(log_path, "w", encoding="utf-8") as f:
            f.write("INFRA_ERROR: %s\n" % e)
        record["status"] = "INFRA_ERROR"
        record["reason"] = str(e)
    record["duration_seconds"] = round(time.time() - started, 3)
    if os.path.exists(log_path):
        record["log_sha256"] = sha256_file(log_path)
    return record


def read_verification_backend(report_dir, name):
    path = os.path.join(report_dir, name)
    if not os.path.isfile(path):
        return None
    try:
        data = load_json(path)
    except Exception as e:
        return {"report": os.path.relpath(path, ROOT), "parse_error": str(e)}
    counts = {}
    if isinstance(data, list):
        rows = data
    elif isinstance(data, dict):
        rows = data.get("rows") or data.get("cases") or data.get("results") or []
    else:
        rows = []
    if isinstance(rows, list):
        for row in rows:
            if not isinstance(row, dict):
                continue
            st = row.get("status") or row.get("observed") or "UNKNOWN"
            counts[str(st)] = counts.get(str(st), 0) + 1
    return {"report": os.path.relpath(path, ROOT), "counts": counts}


def collect_fuzz_artifacts(runner_result):
    fuzz = {}
    for rec in runner_result:
        if rec["id"] != "fuzz-smoke":
            continue
        fuzz["status"] = rec["status"]
        fuzz["duration_seconds"] = rec["duration_seconds"]
        fuzz["seeds"] = rec.get("env", {}).get("FUZZ_SEEDS", "")
        fuzz["limits"] = {"timeout_seconds": rec.get("timeout_seconds", None)}
        corpora = {
            "semantic": os.path.join(ROOT, "tests/compiler/fuzz/semantic_corpus"),
            "seeds": os.path.join(ROOT, "tests/compiler/fuzz/seeds"),
        }
        fuzz["corpus_revision"] = {k: dir_digest(v) for k, v in corpora.items()}
        failures = []
        results_dir = os.path.join(ROOT, "tests/compiler/fuzz/results/ci")
        if os.path.isdir(results_dir):
            for base, _, files in os.walk(results_dir):
                for name in sorted(files):
                    if name in ("last-input",) or "/failures/" in (base + "/"):
                        failures.append(os.path.relpath(os.path.join(base, name), ROOT))
        fuzz["minimized_artifacts"] = sorted(failures)[:50]
    return fuzz


def main():
    ap = argparse.ArgumentParser(description=__doc__,
                                 formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--all", action="store_true")
    ap.add_argument("--base")
    ap.add_argument("--changed-files")
    ap.add_argument("--only")
    ap.add_argument("--report-dir", default=os.path.join(ROOT, "build", "safety-qualification"))
    ap.add_argument("--cplus", default=os.path.join(ROOT, "build", "c+"))
    ap.add_argument("--list", action="store_true")
    ap.add_argument("--env", action="append", default=[])
    ap.add_argument("--include-optional", action="store_true")
    args = ap.parse_args()

    gates_doc = load_json(os.path.join(HERE, "gates.json"))
    impact = load_json(os.path.join(HERE, "change_impact.json"))
    gates = gates_doc["gates"]
    gate_map = {g["id"]: g for g in gates}

    changed_files = []
    matched_rules = {}
    selection = "all"
    selected_ids = [g["id"] for g in gates if args.include_optional or g.get("required", True)]

    if args.only:
        selected_ids = [g for g in args.only.split(",") if g]
        unknown = [g for g in selected_ids if g not in gate_map]
        if unknown:
            print("error: unknown gate(s): %s" % ", ".join(unknown), file=sys.stderr)
            return 2
        selection = "only"
    elif args.changed_files or args.base:
        if args.changed_files:
            with open(args.changed_files, "r", encoding="utf-8") as f:
                changed_files = [l.strip() for l in f if l.strip()]
        else:
            proc = subprocess.run(["git", "diff", "--name-only", "%s...HEAD" % args.base],
                                  cwd=ROOT, stdout=subprocess.PIPE, text=True)
            if proc.returncode != 0:
                print("error: git diff against %s failed" % args.base, file=sys.stderr)
                return 2
            changed_files = [l.strip() for l in proc.stdout.splitlines() if l.strip()]
        selected_ids, matched_rules = select_gates(impact, gates, changed_files)
        selection = "changed-files"
    elif not args.all:
        args.all = True

    if args.list:
        print("gates:")
        for g in gates:
            print("  %-26s required=%s %s" % (g["id"], g.get("required", True), g.get("description", "")))
        print("\nrules:")
        for r in impact["rules"]:
            print("  %-16s -> %s" % (r["name"], ", ".join(r["gates"])))
        return 0

    os.makedirs(args.report_dir, exist_ok=True)
    env_overrides = {}
    for item in args.env:
        if "=" not in item:
            print("error: --env expects KEY=VALUE", file=sys.stderr)
            return 2
        k, v = item.split("=", 1)
        env_overrides[k] = v

    ctx = {"cplus": os.path.abspath(args.cplus), "root": ROOT,
           "report_dir": os.path.abspath(args.report_dir)}

    started = time.time()
    records = []
    for gid in selected_ids:
        gate = gate_map[gid]
        print("== gate %s: %s" % (gid, gate.get("description", "")), flush=True)
        rec = run_gate(gate, ctx, env_overrides)
        rec["timeout_seconds"] = gate.get("timeout", 600)
        records.append(rec)
        print("   %s (%ss)" % (rec["status"], rec["duration_seconds"]), flush=True)
        if os.path.isfile(os.path.join(ROOT, rec["log"])):
            tail = open(os.path.join(ROOT, rec["log"]), encoding="utf-8", errors="replace").read().splitlines()[-3:]
            for line in tail:
                print("   | " + line)

    summary = {s: sum(1 for r in records if r["status"] == s) for s in STATUSES}
    summary["total"] = len(records)

    commit = tool_version(["git", "rev-parse", "HEAD"])
    branch = tool_version(["git", "rev-parse", "--abbrev-ref", "HEAD"])
    run_url = None
    if os.environ.get("GITHUB_RUN_ID"):
        run_url = "%s/%s/actions/runs/%s" % (
            os.environ.get("GITHUB_SERVER_URL", "https://github.com"),
            os.environ.get("GITHUB_REPOSITORY", ""),
            os.environ["GITHUB_RUN_ID"])

    matrix = None
    matrix_path = os.path.join(HERE, "coverage_matrix.json")
    deltas = []
    if os.path.isfile(matrix_path):
        matrix = load_json(matrix_path)
        by_gate = {}
        for entry in matrix.get("entries", []):
            gid = entry.get("evidence_gate")
            if gid:
                by_gate.setdefault(gid, []).append(entry)
        for rec in records:
            for entry in by_gate.get(rec["id"], []):
                if entry.get("status") != rec["status"]:
                    deltas.append({
                        "entry": entry.get("id"),
                        "gate": rec["id"],
                        "baseline": entry.get("status"),
                        "current": rec["status"],
                    })

    report = {
        "schema": 1,
        "issue": 441,
        "generated_at": datetime.datetime.now(datetime.timezone.utc).strftime("%Y-%m-%dT%H:%M:%SZ"),
        "generation_seconds": round(time.time() - started, 2),
        "repository": os.environ.get("GITHUB_REPOSITORY", "haseeb-heaven/c-plus"),
        "commit_sha": commit,
        "branch": branch,
        "workflow_run_url": run_url,
        "host": {
            "system": platform.system(),
            "machine": platform.machine(),
            "target": "%s-%s" % (platform.system().lower().replace("darwin", "macos"),
                                 platform.machine()),
            "release": platform.release(),
        },
        "tool_versions": collect_versions(ctx["cplus"]),
        "selection": {
            "mode": selection,
            "changed_files": changed_files,
            "matched_rules": matched_rules,
            "gates": selected_ids,
        },
        "gates": records,
        "summary": summary,
        "fuzz": collect_fuzz_artifacts(records),
        "verification_backends": {
            "esbmc": read_verification_backend(ctx["report_dir"], "esbmc-report.json"),
            "frama_c": read_verification_backend(ctx["report_dir"], "frama-c-report.json"),
            "notes": [
                "ESBMC BOUNDED_PASS is bounded by the unwind bound and is not a proof.",
                "Frama-C PASS is Eva no-alarm in its analyzed scope, not an ACSL proof.",
                "UNKNOWN/UNSUPPORTED/ERROR are distinct from PASS.",
            ],
        },
        "coverage_matrix_deltas": deltas,
        "known_gaps": [
            "Accepts nothing as PASS except a gate command exiting 0; unsupported, unavailable and not-tested are never passes.",
            "Passing tests are not a proof of complete memory safety.",
        ],
        "artifacts": [],
    }

    for rec in records:
        log_abs = os.path.join(ROOT, rec["log"])
        if os.path.isfile(log_abs):
            report["artifacts"].append({
                "path": rec["log"],
                "sha256": rec.get("log_sha256") or sha256_file(log_abs),
            })

    report_json = os.path.join(ctx["report_dir"], "safety-report.json")
    with open(report_json, "w", encoding="utf-8") as f:
        json.dump(report, f, indent=2, sort_keys=True)
        f.write("\n")

    lines = [
        "# Safety qualification report (issue #441)",
        "",
        "- commit: `%s` (%s)" % (commit, branch),
        "- generated: %s" % report["generated_at"],
        "- host/target: %s / %s" % (report["host"]["system"], report["host"]["target"]),
        "- selection: %s%s" % (selection, " (%s)" % ", ".join(selected_ids) if not changed_files else ""),
        "- summary: %s" % ", ".join("%s=%d" % (s, summary[s]) for s in STATUSES),
        "",
        "| gate | required | status | exit | duration | command |",
        "| --- | --- | --- | --- | --- | --- |",
    ]
    for rec in records:
        cmd = " ".join(rec["command"])
        lines.append("| %s | %s | %s | %s | %ss | `%s` |" % (
            rec["id"], rec["required"], rec["status"], rec["exit_code"],
            rec["duration_seconds"], cmd.replace("|", "\\|")))
    if deltas:
        lines += ["", "## Coverage matrix deltas", ""]
        for d in deltas:
            lines.append("- %s: %s -> %s" % (d["entry"], d["baseline"], d["current"]))
    lines += ["", "A PASS here is evidence for the listed gate only. It is not a proof of complete memory safety."]
    report_md = os.path.join(ctx["report_dir"], "safety-report.md")
    with open(report_md, "w", encoding="utf-8") as f:
        f.write("\n".join(lines) + "\n")

    failed = [r for r in records if r.get("required", True) and r["status"] != "PASS"]
    print("\nsummary: " + ", ".join("%s=%d" % (s, summary[s]) for s in STATUSES))
    print("report: %s" % os.path.relpath(report_json, ROOT))
    if failed:
        print("FAIL-CLOSED: %d required gate(s) not PASS: %s" % (
            len(failed), ", ".join("%s=%s" % (r["id"], r["status"]) for r in failed)))
        return 1
    print("all selected required gates PASS")
    return 0


if __name__ == "__main__":
    sys.exit(main())
