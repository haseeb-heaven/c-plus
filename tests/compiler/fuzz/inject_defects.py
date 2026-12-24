#!/usr/bin/env python3
"""Mutation test: intentionally injected compiler defects must be detected.

For each defect the script patches one compiler source file in place, rebuilds
the affected target, runs the owning fuzz harness in a small deterministic
mode, asserts the harness fails, then restores the file and rebuilds clean.
Nothing is committed and no other file is touched.

This is evidence that the harnesses are not vacuous; it is intentionally NOT
part of the bounded CI gate because it performs a rebuild per mutation.

Run:
    python3 tests/compiler/fuzz/inject_defects.py --build build
"""
import argparse
import json
import os
import pathlib
import shutil
import subprocess
import sys
import time

ROOT = pathlib.Path(__file__).resolve().parents[3]
HERE = pathlib.Path(__file__).resolve().parent


def run(argv, cwd, timeout=180, env=None):
    try:
        p = subprocess.run(argv, cwd=cwd, stdout=subprocess.PIPE,
                           stderr=subprocess.PIPE, timeout=timeout, env=env)
        return (p.returncode, p.stdout.decode("utf-8", "replace"),
                p.stderr.decode("utf-8", "replace"), False)
    except subprocess.TimeoutExpired as e:
        return (None, (e.stdout or b"").decode("utf-8", "replace"),
                (e.stderr or b"").decode("utf-8", "replace"), True)


def build(build_dir, target, timeout=600):
    env = dict(os.environ)
    env["NICE"] = "10"
    cmd = ["nice", "-n", "10", "cmake", "--build", str(build_dir),
           "--target", target, "--parallel", "2"]
    return run(cmd, ROOT, timeout, env)


def make_harness_cmd(kind, build_dir, work):
    """Return (argv, timeout) for a bounded harness run, or None."""
    if kind == "differential":
        return (["python3", str(HERE / "fuzz.py")], 240)
    if kind == "frontend":
        return ([str(build_dir / "cplus_frontend_fuzz")], 120)
    if kind == "typechecker":
        return ([str(build_dir / "cplus_typechecker_fuzz")], 180)
    if kind == "semantic":
        return (["python3", str(HERE / "semantic_fuzz.py"),
                 "--cplus-bin", str(build_dir / "c+")], 180)
    raise ValueError(kind)


DEFECTS = [
    {
        "name": "differential-legacy-miscompile",
        "file": "compiler/Driver/Driver.cpp",
        "find": "  RewrittenSource rewritten = rewriteCPlusSource(text, diags, name, headerMode);\n",
        "replace": ("  RewrittenSource rewritten = rewriteCPlusSource(text, diags, name, headerMode);\n"
                    "  if (mode == Mode::LegacyC) {\n"
                    "    for (char &c : rewritten.text)\n"
                    "      if (c == '1') c = '2';\n"
                    "  }\n"),
        "target": "c+",
        "harness": "differential",
        "argv_suffix": [],
        "env": {"FUZZ_CASES": "12", "FUZZ_SEED": "0x5EED1234",
                "FUZZ_WORKERS": "1", "FUZZ_STRICT": "1",
                "FUZZ_MAX_MINIMIZED": "1", "FUZZ_MIN_BUDGET": "5"},
        "expect": "divergence",
    },
    {
        "name": "frontend-lexer-offset",
        "file": "compiler/Sema/CPlusLexer.cpp",
        "find": "  eof.offset = n;\n",
        "replace": "  eof.offset = n + 1;\n",
        "target": "cplus_frontend_fuzz",
        "harness": "frontend",
        "argv_suffix": ["--target", "lexer", "--corpus",
                        str(HERE / "seeds"), "--corpus", str(HERE / "corpus"),
                        "--iterations", "5", "--seed", "1",
                        "--max-seconds", "100000"],
        "expect": "FUZZ-INVARIANT-VIOLATION",
    },
    {
        "name": "frontend-raii-idempotence",
        "file": "compiler/Sema/RaiiLowering.cpp",
        "find": ("  Lowering lowering(source, std::move(resourceTypes), diags, filename, mode,\n"
                 "                    strict);\n"
                 "  return lowering.run();\n"),
        "replace": ("  Lowering lowering(source, std::move(resourceTypes), diags, filename, mode,\n"
                    "                    strict);\n"
                    "  LoweredSource out = lowering.run();\n"
                    "  out.text += \" void __fuzz_drop(void) { _drop(&fuzz); }\\n\";\n"
                    "  return out;\n"),
        "target": "cplus_frontend_fuzz",
        "harness": "frontend",
        "argv_suffix": ["--target", "raii", "--corpus",
                        str(HERE / "seeds"), "--corpus", str(HERE / "corpus"),
                        "--iterations", "8", "--seed", "1",
                        "--max-seconds", "100000"],
        "expect": "FUZZ-INVARIANT-VIOLATION",
    },
    {
        "name": "typechecker-destructor-rule",
        "file": "compiler/Sema/TypeChecker.cpp",
        "find": "        if (!hasDrop) {\n",
        "replace": "        if (false && !hasDrop) {\n",
        "target": "cplus_typechecker_fuzz",
        "harness": "typechecker",
        "argv_suffix": ["--corpus", str(HERE / "typechecker_seeds"),
                        "--iterations", "10", "--seed", "1",
                        "--max-seconds", "100000"],
        "expect": "FUZZ-INVARIANT-VIOLATION",
    },
    {
        "name": "semantic-nonnull-disabled",
        "file": "compiler/Sema/NonNullCheck.cpp",
        "find": ("  Checker checker(source, diags, filename);\n"
                 "  checker.run();\n"),
        "replace": "  (void)source;\n  (void)diags;\n  (void)filename;\n",
        "target": "c+",
        "harness": "semantic",
        "argv_suffix": ["--subsystems", "nullability", "--cases", "5",
                        "--seed", "0x5EED1234", "--workers", "2", "--strict"],
        "expect": "semantic failure",
    },
    {
        "name": "frontend-bounds-determinism",
        "file": "compiler/Sema/StaticBoundsCheck.cpp",
        "find": ("  Checker checker(source, arrayLengths, diags, filename);\n"
                 "  checker.run();\n"),
        "replace": ("  static int fuzz_calls = 0;\n"
                    "  if ((++fuzz_calls % 2) == 0)\n"
                    "    diags.error(\"injected nondeterministic bounds diagnostic\",\n"
                    "                filename);\n"
                    "  Checker checker(source, arrayLengths, diags, filename);\n"
                    "  checker.run();\n"),
        "target": "cplus_frontend_fuzz",
        "harness": "frontend",
        "argv_suffix": ["--target", "bounds", "--corpus",
                        str(HERE / "seeds"), "--corpus", str(HERE / "corpus"),
                        "--iterations", "5", "--seed", "1",
                        "--max-seconds", "100000"],
        "expect": "FUZZ-INVARIANT-VIOLATION",
    },
    {
        "name": "semantic-ast-safety-disabled",
        "file": "compiler/Sema/AstSafetyCheck.cpp",
        "find": ("    const std::map<std::string, OwnershipSummary> &siblingSummaries) {\n"
                 "  // A prior TU must not leak its sites into this one.\n"),
        "replace": ("    const std::map<std::string, OwnershipSummary> &siblingSummaries) {\n"
                    "  (void)loweredC; (void)filename; (void)backendArgs; (void)diags;\n"
                    "  (void)strict; (void)siblingSummaries;\n"
                    "  return;\n"
                    "  // A prior TU must not leak its sites into this one.\n"),
        "target": "c+",
        "harness": "semantic",
        "argv_suffix": ["--subsystems", "ast-safety", "--cases", "4",
                        "--seed", "0x5EED1234", "--workers", "2", "--strict"],
        "expect": "semantic failure",
    },
    {
        "name": "semantic-raii-cleanup-dropped",
        "file": "compiler/Sema/RaiiLowering.cpp",
        "find": ("  Lowering lowering(source, std::move(resourceTypes), diags, filename, mode,\n"
                 "                    strict);\n"
                 "  return lowering.run();\n"),
        "replace": ("  Lowering lowering(source, std::move(resourceTypes), diags, filename, mode,\n"
                    "                    strict);\n"
                    "  LoweredSource out = lowering.run();\n"
                    "  out.text = source;\n"
                    "  return out;\n"),
        "target": "c+",
        "harness": "semantic",
        "argv_suffix": ["--subsystems", "raii-ownership", "--cases", "6",
                        "--seed", "0x5EED1234", "--workers", "2", "--strict"],
        "expect": "semantic failure",
    },
    {
        "name": "semantic-exception-lowering-disabled",
        "file": "compiler/Sema/CPlusRewriter.cpp",
        "find": ("std::string lowerExceptionsImpl(const std::string &source, unsigned &counter,\n"
                 "                                bool &changed, DiagnosticEngine *diags,\n"
                 "                                const std::string &filename) {\n"
                 "  std::string out;\n"),
        "replace": ("std::string lowerExceptionsImpl(const std::string &source, unsigned &counter,\n"
                    "                                bool &changed, DiagnosticEngine *diags,\n"
                    "                                const std::string &filename) {\n"
                    "  (void)counter; (void)changed; (void)diags; (void)filename;\n"
                    "  return source;\n"
                    "  std::string out;\n"),
        "target": "c+",
        "harness": "semantic",
        "argv_suffix": ["--subsystems", "exceptions", "--cases", "3",
                        "--seed", "0x5EED1234", "--workers", "2", "--strict"],
        "expect": "semantic failure",
    },
    {
        "name": "semantic-cross-tu-sidecar-dropped",
        "file": "compiler/Analysis/OwnershipSummary.cpp",
        "find": ("bool writeOwnershipSummarySidecar(\n"
                 "    const std::string &path, const std::string &sourceName,\n"
                 "    const std::map<std::string, OwnershipSummary> &summaries,\n"
                 "    std::string *err) {\n"),
        "replace": ("bool writeOwnershipSummarySidecar(\n"
                    "    const std::string &path, const std::string &sourceName,\n"
                    "    const std::map<std::string, OwnershipSummary> &summaries,\n"
                    "    std::string *err) {\n"
                    "  (void)path; (void)sourceName; (void)summaries; (void)err;\n"
                    "  return true;\n"),
        "target": "c+",
        "harness": "semantic",
        "argv_suffix": ["--subsystems", "cross-tu", "--cases", "8",
                        "--seed", "0x5EED1234", "--workers", "2", "--strict"],
        "expect": "semantic failure",
    },
]


def run_defect(defect, build_dir, work_root):
    path = ROOT / defect["file"]
    original = path.read_text()
    if defect["find"] not in original:
        return {"name": defect["name"], "status": "HARNESS-ERROR",
                "detail": "mutation anchor not found"}
    mutated = original.replace(defect["find"], defect["replace"], 1)
    if mutated == original:
        return {"name": defect["name"], "status": "HARNESS-ERROR",
                "detail": "mutation did not change the file"}
    started = time.time()
    path.write_text(mutated)
    try:
        rc, out, err, to = build(build_dir, defect["target"])
        if to or rc != 0:
            return {"name": defect["name"], "status": "HARNESS-ERROR",
                    "detail": "rebuild failed: " + (err or out)[-500:]}
        work = work_root / defect["name"]
        if work.exists():
            shutil.rmtree(work)
        work.mkdir(parents=True)
        argv, timeout = make_harness_cmd(defect["harness"], build_dir, work)
        argv = argv + defect["argv_suffix"]
        env = dict(os.environ)
        env.update(defect.get("env", {}))
        if defect["harness"] == "differential":
            env.setdefault("CPLUS_BIN", str(build_dir / "c+"))
        if defect["harness"] == "semantic":
            argv = argv + ["--results", str(work / "res")]
        if defect["harness"] in ("frontend", "typechecker"):
            argv = argv + ["--results", str(work / "res")]
        rc2, out2, err2, to2 = run(argv, ROOT, timeout, env)
        combined = out2 + "\n" + err2
        detected = (not to2) and rc2 not in (0, None)
        if defect["harness"] == "differential":
            detected = detected and ("mismatch" in combined.lower() or
                                     "divergence" in combined.lower() or
                                     "fail" in combined.lower())
        else:
            detected = detected and (defect["expect"] in combined or
                                     "FAIL" in combined or
                                     "failure" in combined.lower())
        return {
            "name": defect["name"],
            "status": "DETECTED" if detected else "NOT-DETECTED",
            "rc": rc2,
            "timeout": to2,
            "detail": (combined.strip().splitlines() or [""])[-1][:300],
            "seconds": round(time.time() - started, 1),
        }
    finally:
        path.write_text(original)
        build(build_dir, defect["target"])


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--build", default=str(ROOT / "build"))
    ap.add_argument("--only", default="", help="comma-separated defect names")
    ap.add_argument("--results", default=str(HERE / "results" / "defect-injection"))
    args = ap.parse_args()
    build_dir = pathlib.Path(args.build).resolve()
    results = pathlib.Path(args.results)
    work_root = results / "work"
    work_root.mkdir(parents=True, exist_ok=True)
    selected = DEFECTS
    if args.only:
        names = set(args.only.split(","))
        selected = [d for d in DEFECTS if d["name"] in names]
    rows = []
    for defect in selected:
        print("== injecting %s" % defect["name"], flush=True)
        row = run_defect(defect, build_dir, work_root)
        rows.append(row)
        print("   %s %s" % (row["status"], row.get("detail", "")), flush=True)
    summary = {"results": rows,
               "detected": sum(1 for r in rows if r["status"] == "DETECTED"),
               "total": len(rows)}
    results.mkdir(parents=True, exist_ok=True)
    (results / "summary.json").write_text(json.dumps(summary, indent=2) + "\n")
    print("%d/%d injected defects detected"
          % (summary["detected"], summary["total"]))
    return 0 if summary["detected"] == summary["total"] else 1


if __name__ == "__main__":
    sys.exit(main())
