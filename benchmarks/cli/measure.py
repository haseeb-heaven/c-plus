#!/usr/bin/env python3
"""Wall-clock benchmark for one Blood CLI tool (or its C+ port).

Usage:
  measure.py --binary /path/to/bgrep [--tool bgrep] [--repeats 11]
             [--corpus DIR] [--expect FILE] [--record FILE] [--tsv FILE]

The workload is inferred from --tool, or from --binary's basename when --tool
is omitted. A C+ port name (cawk, cjq, ctools, cgrep, cfd, cdu) selects the
workload of the Blood tool it ports. Every
repeat is a real end-to-end process run on the fixed corpus from
gen_corpus.py, and its output is hashed and compared with expected.json so a
binary that skips work fails verification instead of timing fast.
"""

import argparse
import hashlib
import json
import os
import platform
import shutil
import statistics
import subprocess
import sys
import tempfile
import time

HERE = os.path.dirname(os.path.abspath(__file__))
DEFAULT_CORPUS = os.path.join(HERE, "out", "corpus")
DEFAULT_EXPECT = os.path.join(HERE, "expected.json")

WORKLOADS = {
    "bgrep": {
        "args": ["--no-heading", "-n", "-F", "needle_7f3a", "tree"],
        "verify": "stdout",
        "sort_lines": True,
    },
    "bfd": {
        "args": ["--type", "f", "--no-ignore", r"file_.*\.log$", "tree"],
        "verify": "stdout",
        "sort_lines": True,
    },
    "bdu": {
        "args": ["--apparent", "-s", "tree"],
        "verify": "stdout",
    },
    "bjq": {
        "args": ["-c", ".[] | select(.score >= 90) | {id, name}", "data.json"],
        "verify": "stdout",
    },
    "bawk": {
        "args": ["-F", "\t", "$3 >= 900 { sum += $3; n++ } END { printf \"%d %.2f\\n\", n, sum / n }", "records.tsv"],
        "verify": "stdout",
    },
    "ctools": {
        "args": ["shim", "--all", "--dir", "<scratch>"],
        "verify": "shims",
        "shims": ["awk", "du", "fd", "jq", "rg"],
    },
    "casket": {
        "args": ["run", "<action>", "<dest>"],
        "verify": "file",
        "file": "out/o.txt",
    },
}

ALIASES = {
    "cawk": "bawk",
    "cjq": "bjq",
    "ctools": "blood-tools",
    "cgrep": "bgrep",
    "cfd": "bfd",
    "cdu": "bdu",
}


def sha256_bytes(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def sha256_file(path: str) -> str:
    h = hashlib.sha256()
    with open(path, "rb") as fh:
        for chunk in iter(lambda: fh.read(1 << 20), b""):
            h.update(chunk)
    return h.hexdigest()


def sha256_stdout(path: str, sort_lines: bool) -> str:
    if not sort_lines:
        return sha256_file(path)
    with open(path, "rb") as fh:
        lines = sorted(fh.read().splitlines())
    return sha256_bytes(b"\n".join(lines) + b"\n")


def write_casket_action(path: str, corpus: str) -> None:
    action = {
        "roots": [
            {"name": "bin", "kind": "read", "source": "/bin"},
            {"name": "src", "kind": "read", "source": os.path.join(corpus, "tree")},
            {"name": "work", "kind": "copy", "source": "src"},
            {"name": "out", "kind": "output"},
        ],
        "cwd": {"root": "work"},
        "argv": [
            {"root": "bin", "suffix": "sh"},
            {"text": "-c"},
            {"text": 'cat d00/file_00_000.txt > "$out/o.txt"'},
        ],
        "env": [
            {"name": "PATH", "value": {"root": "bin"}},
            {"name": "out", "value": {"root": "out"}},
        ],
        "network": "off",
    }
    with open(path, "w", encoding="utf-8") as fh:
        json.dump(action, fh)


def run_once(binary: str, tool: str, spec: dict, corpus: str, scratch: str) -> tuple:
    """Run one repeat; return (seconds, digest, error)."""
    verify = spec["verify"]
    args = list(spec["args"])
    stdout_path = None
    dest = None
    if tool == "ctools":
        shim_dir = os.path.join(scratch, "shims")
        shutil.rmtree(shim_dir, ignore_errors=True)
        args = [a.replace("<scratch>", shim_dir) for a in args]
    elif tool == "casket":
        action_path = os.path.join(scratch, "action.json")
        write_casket_action(action_path, os.path.abspath(corpus))
        dest = os.path.join(scratch, "result")
        shutil.rmtree(dest, ignore_errors=True)
        args = [a.replace("<action>", action_path).replace("<dest>", dest) for a in args]
    else:
        stdout_path = os.path.join(scratch, "stdout")

    start = time.perf_counter_ns()
    if verify == "stdout":
        with open(stdout_path, "wb") as out_fh:
            proc = subprocess.run([binary, *args], cwd=corpus, stdout=out_fh, stderr=subprocess.PIPE)
        elapsed = (time.perf_counter_ns() - start) / 1e6
        if proc.returncode != 0:
            return elapsed, None, f"exit {proc.returncode}: {proc.stderr.decode(errors='replace').strip()[:200]}"
        return elapsed, sha256_stdout(stdout_path, spec.get("sort_lines", False)), None

    proc = subprocess.run([binary, *args], cwd=scratch, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    elapsed = (time.perf_counter_ns() - start) / 1e6
    if proc.returncode != 0:
        return elapsed, None, f"exit {proc.returncode}: {proc.stderr.decode(errors='replace').strip()[:200]}"
    if verify == "shims":
        shim_dir = os.path.join(scratch, "shims")
        missing = [name for name in spec["shims"] if not os.path.isfile(os.path.join(shim_dir, name))]
        if missing:
            return elapsed, None, f"missing shims: {', '.join(missing)}"
        digest = sha256_bytes(("\n".join(sorted(spec["shims"]))).encode())
        return elapsed, digest, None
    result_file = os.path.join(dest, spec["file"])
    if not os.path.isfile(result_file):
        return elapsed, None, f"missing output file {spec['file']}"
    return elapsed, sha256_file(result_file), None


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--binary", required=True)
    ap.add_argument("--tool", default=None)
    ap.add_argument("--repeats", type=int, default=11)
    ap.add_argument("--corpus", default=DEFAULT_CORPUS)
    ap.add_argument("--expect", default=DEFAULT_EXPECT)
    ap.add_argument("--record", default=None, help="write observed digests to this JSON file")
    ap.add_argument("--tsv", default=None, help="append one result row to this TSV file")
    ap.add_argument("--label", default=None, help="label for the row (default: binary version string)")
    args = ap.parse_args()

    tool = args.tool or os.path.basename(args.binary)
    workload = ALIASES.get(tool, tool)
    if workload not in WORKLOADS:
        known = sorted(WORKLOADS) + sorted(ALIASES)
        print(f"unknown tool {tool!r}; known: {', '.join(known)}", file=sys.stderr)
        return 2
    if args.repeats < 1:
        print("--repeats must be >= 1", file=sys.stderr)
        return 2
    if not os.path.isdir(args.corpus):
        print(f"corpus not found at {args.corpus}; run gen_corpus.py first", file=sys.stderr)
        return 2

    spec = WORKLOADS[workload]
    expected = {}

    expected_sha = None
    if not args.record and os.path.isfile(args.expect):
        with open(args.expect, encoding="utf-8") as fh:
            expected = json.load(fh)
        expected_sha = expected.get(workload, {}).get("sha256")

    times, digests, errors = [], [], []
    with tempfile.TemporaryDirectory(prefix=f"cli-bench-{tool}-") as scratch:
        for _ in range(args.repeats):
            elapsed, digest, err = run_once(args.binary, tool, spec, args.corpus, scratch)
            times.append(elapsed)
            if err:
                errors.append(err)
            else:
                digests.append(digest)

    if errors:
        print(f"FAIL {tool}: {errors[0]}", file=sys.stderr)
        return 1
    if len(set(digests)) != 1:
        print(f"FAIL {tool}: output differs between repeats", file=sys.stderr)
        return 1
    digest = digests[0]
    status = "PASS"
    if expected_sha is not None and expected_sha != digest:
        status = "DIGEST-MISMATCH"
    if status != "PASS":
        print(f"FAIL {tool}: output digest {digest} != expected {expected_sha}", file=sys.stderr)
        return 1

    if args.record:
        record = {}
        if os.path.isfile(args.record):
            with open(args.record, encoding="utf-8") as fh:
                record = json.load(fh)
        record[workload] = {"sha256": digest}
        with open(args.record, "w", encoding="utf-8") as fh:
            json.dump(record, fh, indent=2, sort_keys=True)
            fh.write("\n")

    label = args.label
    if not label:
        try:
            label = subprocess.run([args.binary, "--version"], capture_output=True, text=True, timeout=5).stdout.strip().splitlines()[0]
        except (OSError, subprocess.SubprocessError):
            label = os.path.basename(args.binary)

    median = statistics.median(times)
    low, high = min(times), max(times)
    spread = high - low
    rel = (spread / median * 100.0) if median > 0 else 0.0
    row = {
        "tool": tool,
        "label": label,
        "binary": os.path.abspath(args.binary),
        "platform": f"{platform.system()} {platform.machine()}",
        "repeats": str(args.repeats),
        "median_ms": f"{median:.2f}",
        "min_ms": f"{low:.2f}",
        "max_ms": f"{high:.2f}",
        "spread_ms": f"{spread:.2f}",
        "spread_pct": f"{rel:.1f}",
        "sha256": digest[:16],
        "status": status,
    }
    print(f"{tool}: {status}  median={median:.2f} ms  min={low:.2f}  max={high:.2f}  spread={spread:.2f} ms ({rel:.1f}%)  repeats={args.repeats}  [{label}]")
    if args.tsv:
        header = ["tool", "label", "platform", "repeats", "median_ms", "min_ms", "max_ms", "spread_ms", "spread_pct", "sha256", "status"]
        write_header = not os.path.exists(args.tsv) or os.path.getsize(args.tsv) == 0
        with open(args.tsv, "a", encoding="utf-8") as fh:
            if write_header:
                fh.write("\t".join(header) + "\n")
            fh.write("\t".join(row[k] for k in header) + "\n")
    return 0


if __name__ == "__main__":
    sys.exit(main())
