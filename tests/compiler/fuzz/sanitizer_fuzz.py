#!/usr/bin/env python3
"""Bounded ASan/UBSan fuzzing for C+ (issue #409).

Two independent layers, both bounded and deterministic:

1. Runtime sanitizers on generated, well-defined C+ programs.  Each program
   is built with `c+ --default --sanitize=address,undefined`, run, and must
   exit 0 with the exact expected stdout and no sanitizer banner.  This
   verifies the generated program and its lowered runtime instrumentation,
   not undefined behaviour as a differential oracle.
2. Optional compiler-side sanitizers: when ``--sanitized-fuzzer`` points at a
   `cplus_frontend_fuzz` / `cplus_typechecker_fuzz` built with
   `-DCPLUS_SANITIZE_FUZZ=ON`, the seeded mutation targets run under ASan+UBSan
   and any sanitizer report fails the gate.

Platform support is *probed*, never assumed: each sanitizer set is compiled
into a tiny control program with the host Clang, run, and recorded as
SUPPORTED or UNSUPPORTED with the concrete reason.  Unsupported sets are
listed as UNSUPPORTED (never as PASS).  An ASan negative control (a deliberate
heap-buffer-overflow) must be DETECTED; if the sanitizer is inactive the
control fails instead of producing a silent pass.
"""
import argparse
import json
import os
import pathlib
import random
import shutil
import subprocess
import sys
import time

ROOT = pathlib.Path(__file__).resolve().parents[3]
HERE = pathlib.Path(__file__).resolve().parent


def run(argv, cwd=None, timeout=30, stdin=None):
    try:
        p = subprocess.run(argv, cwd=cwd, input=stdin, stdout=subprocess.PIPE,
                           stderr=subprocess.PIPE, timeout=timeout)
        return (p.returncode, p.stdout.decode("utf-8", "replace"),
                p.stderr.decode("utf-8", "replace"), False)
    except subprocess.TimeoutExpired as e:
        return (None, (e.stdout or b"").decode("utf-8", "replace"),
                (e.stderr or b"").decode("utf-8", "replace"), True)


def compose_probe():
    """Find a host Clang compiler that can compile sanitizer probes."""
    env = os.environ.get("CPLUS_CLANG")
    candidates = [env] if env else []
    candidates += ["clang", "/usr/bin/clang", "cc", "gcc"]
    for c in candidates:
        if not c:
            continue
        path = shutil.which(c) if not os.path.isabs(c) else c
        if path and os.path.exists(path):
            return path
    return None


def sanitizer_matrix(work, timeout):
    cc = compose_probe()
    results = []
    if not cc:
        return results
    program = "int main(void){return 0;}\n"
    for name, flag in [
        ("address", "address"),
        ("undefined", "undefined"),
        ("address+undefined", "address,undefined"),
        ("memory", "memory"),
        ("thread", "thread"),
        ("leak", "leak"),
    ]:
        src = work / ("probe-%s.c" % name.replace("+", "_"))
        exe = work / ("probe-%s.bin" % name.replace("+", "_"))
        src.write_text(program)
        rc, out, err, to = run(
            [cc, "-fsanitize=%s" % flag, str(src), "-o", str(exe)],
            work, timeout)
        if to:
            results.append({"sanitizer": name, "status": "UNSUPPORTED",
                            "reason": "compile timed out"})
            continue
        if rc != 0:
            results.append({"sanitizer": name, "status": "UNSUPPORTED",
                            "reason": (err.strip().splitlines() or ["compile failed"])[0][:200]})
            continue
        rc2, out2, err2, to2 = run([str(exe)], work, timeout)
        if to2 or rc2 != 0:
            results.append({"sanitizer": name, "status": "UNSUPPORTED",
                            "reason": "probe build did not run cleanly"})
            continue
        results.append({"sanitizer": name, "status": "SUPPORTED", "reason": ""})
    return results


def negative_control(work, cc, timeout):
    """A deliberate heap overflow must be caught by ASan."""
    if not cc:
        return {"status": "UNSUPPORTED", "reason": "no host clang"}
    src = work / "asan-control.c"
    exe = work / "asan-control.bin"
    src.write_text(
        "#include <stdlib.h>\n"
        "int main(void) {\n"
        "  volatile int *p = (int *)malloc(sizeof(int) * 2);\n"
        "  if (!p) return 2;\n"
        "  p[2] = 7;\n"
        "  int v = p[2];\n"
        "  free((void *)p);\n"
        "  return v == 7 ? 0 : 1;\n"
        "}\n")
    rc, out, err, to = run(
        [cc, "-fsanitize=address", "-g", "-O0", str(src), "-o", str(exe)],
        work, timeout)
    if to or rc != 0:
        return {"status": "UNSUPPORTED",
                "reason": "host ASan build failed"}
    rc2, out2, err2, to2 = run([str(exe)], work, timeout)
    if to2:
        return {"status": "FAIL", "reason": "control program timed out"}
    if rc2 == 0 or "AddressSanitizer" not in err2:
        return {"status": "FAIL",
                "reason": "ASan did not report the intentional overflow"}
    return {"status": "DETECTED", "detail": "heap-buffer-overflow reported"}


RUNTIME_CASES = [
    ("array-sum", "int main(void) {\n"
     "  int a[4] = {1, 2, 3, 4};\n"
     "  int s = 0;\n"
     "  for (int i = 0; i < 4; i++) s += a[i];\n"
     "  printf(\"%d\\n\", s);\n"
     "  return 0;\n"
     "}\n", "10\n"),
    ("heap-roundtrip", "#include <stdlib.h>\n"
     "int main(void) {\n"
     "  int *p = (int *)malloc(sizeof(int) * 4);\n"
     "  if (!p) return 1;\n"
     "  for (int i = 0; i < 4; i++) p[i] = i * 3;\n"
     "  int s = p[0] + p[1] + p[2] + p[3];\n"
     "  free(p);\n"
     "  printf(\"%d\\n\", s);\n"
     "  return 0;\n"
     "}\n", "18\n"),
    ("resource-scope", "#include <stdio.h>\n"
     "#include \"cplus/cplus.h\"\n"
     "resource struct R { int id; };\n"
     "void R_drop(R *r) { if (r->id) { printf(\"D%d\\n\", r->id); r->id = 0; } }\n"
     "int main(void) {\n"
     "  R a = {1};\n"
     "  { R b = {2}; }\n"
     "  printf(\"END\\n\");\n"
     "  return 0;\n"
     "}\n", "D2\nEND\nD1\n"),
    ("exception-catch", "#include <stdio.h>\n"
     "#include \"cplus/cplus.h\"\n"
     "int main(void) {\n"
     "  try { printf(\"before\\n\"); throw \"boom\"; printf(\"after\\n\"); }\n"
     "  catch (Exception ex) { printf(\"caught %d %s\\n\", ex.code, ex.message); }\n"
     "  printf(\"done\\n\");\n"
     "  return 0;\n"
     "}\n", "before\ncaught 1 boom\ndone\n"),
]


THREAD_CASES = [
    ("thread-atomic", "#include <pthread.h>\n"
     "#include <stdatomic.h>\n"
     "static atomic_int c;\n"
     "static int dummy;\n"
     "static void *w(void *p) { (void)p; atomic_fetch_add(&c, 1); "
     "return (void *)&dummy; }\n"
     "int main(void) {\n"
     "  pthread_t a = 0, b = 0;\n"
     "  pthread_create(&a, 0, w, 0); pthread_create(&b, 0, w, 0);\n"
     "  pthread_join(a, 0); pthread_join(b, 0);\n"
     '  printf("%d\\n", atomic_load(&c));\n'
     "  return 0;\n"
     "}\n", "2\n"),
    ("thread-mutex", "#include <pthread.h>\n"
     "static int g;\n"
     "static pthread_mutex_t m = PTHREAD_MUTEX_INITIALIZER;\n"
     "static int dummy;\n"
     "static void *w(void *p) { (void)p;\n"
     "  pthread_mutex_lock(&m); g++; pthread_mutex_unlock(&m);\n"
     "  return (void *)&dummy; }\n"
     "int main(void) {\n"
     "  pthread_t a = 0, b = 0;\n"
     "  pthread_create(&a, 0, w, 0); pthread_create(&b, 0, w, 0);\n"
     "  pthread_join(a, 0); pthread_join(b, 0);\n"
     '  printf("%d\\n", g);\n'
     "  return 0;\n"
     "}\n", "2\n"),
]

THREAD_RACE_CONTROL = (
    "#include <pthread.h>\n"
    "#include <stdio.h>\n"
    "static int g;\n"
    "static void *w(void *p) { (void)p; g++; return p; }\n"
    "int main(void) {\n"
    "  pthread_t a = 0, b = 0;\n"
    "  pthread_create(&a, 0, w, 0); pthread_create(&b, 0, w, 0);\n"
    "  pthread_join(a, 0); pthread_join(b, 0);\n"
    '  printf("%d\\n", g);\n'
    "  return 0;\n"
    "}\n")


def run_thread_sanitizers(work, bin_path, supported, timeout):
    records = []
    for name, body, expected in THREAD_CASES:
        src = work / ("tsan-%s.cp" % name)
        exe = work / ("tsan-%s.bin" % name)
        src.write_text("#include <stdio.h>\n" + body)
        rc, out, err, to = run(
            [str(bin_path), "--default", "--sanitize=thread", str(src),
             "-o", str(exe)], work, timeout)
        rec = {"case": name, "stage": "build", "rc": rc}
        if to or rc != 0:
            rec.update({"status": "FAIL",
                        "detail": "build failed: " + err.strip()[:300]})
            records.append(rec)
            continue
        rc2, out2, err2, to2 = run([str(exe)], work, timeout)
        banner = "ThreadSanitizer" in err2 + out2
        ok = (not to2 and rc2 == 0 and out2 == expected and not banner)
        rec.update({"stage": "run", "rc": rc2, "status": "PASS" if ok else "FAIL",
                    "detail": "" if ok else
                    "rc=%r stdout=%r stderr=%r" % (rc2, out2[:200], err2[:400])})
        records.append(rec)
    return records


def thread_negative_control(work, bin_path, timeout):
    src = work / "tsan-control.c"
    exe = work / "tsan-control.bin"
    src.write_text(THREAD_RACE_CONTROL)
    rc, out, err, to = run(
        [str(bin_path), "--legacy-c", "--sanitize=thread", str(src),
         "-o", str(exe)], work, timeout)
    if to or rc != 0:
        return {"status": "UNSUPPORTED", "reason": "TSan control build failed"}
    rc2, out2, err2, to2 = run([str(exe)], work, timeout)
    if to2:
        return {"status": "FAIL", "reason": "control program timed out"}
    if "ThreadSanitizer" not in err2 + out2:
        return {"status": "FAIL",
                "reason": "TSan did not report the intentional data race"}
    return {"status": "DETECTED", "detail": "ThreadSanitizer data race reported"}


def run_runtime_sanitizers(args, work, results, bin_path):
    records = []
    for idx in range(args.cases):
        name, body, expected = RUNTIME_CASES[idx % len(RUNTIME_CASES)]
        variant = "v%d-%08x" % (idx, (args.seed_int + idx * 0x9E3779B1) & 0xFFFFFFFF)
        src = work / ("rt-%s-%s.cp" % (name, variant))
        exe = work / ("rt-%s-%s.bin" % (name, variant))
        src.write_text("#include <stdio.h>\n" + body)
        rc, out, err, to = run(
            [str(bin_path), "--default", "--sanitize=address,undefined",
             str(src), "-o", str(exe)], work, args.timeout)
        rec = {"case": name, "variant": variant, "stage": "build", "rc": rc}
        if to or rc != 0:
            rec.update({"status": "FAIL",
                        "detail": "build failed: " + err.strip()[:300]})
            records.append(rec)
            continue
        rc2, out2, err2, to2 = run([str(exe)], work, args.timeout)
        sanitizer_banner = any(m in err2 + out2 for m in (
            "AddressSanitizer", "UndefinedBehaviorSanitizer",
            "runtime error:", "MemorySanitizer", "ThreadSanitizer"))
        ok = (not to2 and rc2 == 0 and out2 == expected and not sanitizer_banner)
        rec.update({"stage": "run", "rc": rc2, "status": "PASS" if ok else "FAIL",
                    "detail": "" if ok else
                    "rc=%r stdout=%r stderr=%r" % (rc2, out2[:200], err2[:300])})
        records.append(rec)
    return records


def run_sanitized_fuzzer(args, work, results):
    bin_path = pathlib.Path(args.sanitized_fuzzer).resolve()
    if not bin_path.exists():
        return {"status": "UNSUPPORTED",
                "reason": "sanitized fuzzer not built: %s" % bin_path}
    records = []
    env = dict(os.environ)
    env.setdefault("ASAN_OPTIONS", "detect_leaks=0:abort_on_error=1")
    env.setdefault("UBSAN_OPTIONS", "halt_on_error=1:print_stacktrace=1")
    targets = args.sanitized_targets.split(",")
    for target in targets:
        target = target.strip()
        if not target:
            continue
        out_dir = work / ("san-" + target)
        argv = [str(bin_path)]
        is_type = bin_path.name.startswith("cplus_typechecker")
        if not is_type:
            argv += ["--target", target]
        seeds = pathlib.Path(args.sanitized_corpus)
        if is_type:
            argv += ["--corpus", str(seeds / "typechecker_seeds"),
                     "--corpus", str(seeds / "seeds")]
        else:
            argv += ["--corpus", str(seeds / "seeds"),
                     "--corpus", str(seeds / "corpus")]
        argv += ["--iterations", str(args.sanitized_iterations),
                 "--seed", "1", "--max-seconds", "100000",
                 "--results", str(out_dir)]
        try:
            p = subprocess.run(argv, cwd=work, stdout=subprocess.PIPE,
                               stderr=subprocess.PIPE,
                               timeout=args.timeout * 20, env=env)
        except subprocess.TimeoutExpired:
            records.append({"target": target, "status": "FAIL",
                            "rc": None, "detail": "sanitized run timed out"})
            continue
        out = p.stdout.decode("utf-8", "replace")
        err = p.stderr.decode("utf-8", "replace")
        banner = any(m in out + err for m in (
            "ERROR: AddressSanitizer", "ERROR: LeakSanitizer",
            "runtime error:", "UndefinedBehaviorSanitizer"))
        ok = p.returncode == 0 and not banner
        records.append({"target": target, "status": "PASS" if ok else "FAIL",
                        "rc": p.returncode,
                        "detail": "" if ok else (err[-500:] or out[-500:])})
    return {"status": "PASS" if all(r["status"] == "PASS" for r in records)
            else "FAIL", "targets": records}


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--cplus-bin", default=os.environ.get("CPLUS_BIN",
                                                          str(ROOT / "build" / "c+")))
    ap.add_argument("--seed", default="0x5EED1234")
    ap.add_argument("--cases", type=int, default=8)
    ap.add_argument("--thread-cases", type=int, default=2)
    ap.add_argument("--timeout", type=int, default=30)
    ap.add_argument("--results", default=str(HERE / "results" / "sanitizers"))
    ap.add_argument("--strict", action="store_true",
                    default=os.environ.get("FUZZ_STRICT", "").strip().lower()
                    in ("1", "true", "yes"))
    ap.add_argument("--sanitized-fuzzer", default="")
    ap.add_argument("--sanitized-targets", default="lexer,pipeline,bounds")
    ap.add_argument("--sanitized-iterations", type=int, default=200)
    ap.add_argument("--sanitized-corpus", default=str(HERE))
    args = ap.parse_args()
    args.seed_int = int(args.seed, 0)
    bin_path = pathlib.Path(args.cplus_bin)
    if not bin_path.exists():
        print("error: C+ compiler not found at %s" % bin_path, file=sys.stderr)
        return 1
    results = pathlib.Path(args.results)
    work = results / "work"
    if results.exists():
        shutil.rmtree(results)
    work.mkdir(parents=True)

    started = time.time()
    matrix = sanitizer_matrix(work, args.timeout)
    cc = compose_probe()
    control = negative_control(work, cc, args.timeout)
    au = next((m for m in matrix if m["sanitizer"] == "address+undefined"),
              None)
    if au is not None and au["status"] != "SUPPORTED":
        reason = "address+undefined: " + au["reason"]
        runtime = [{"case": name, "variant": "unsupported",
                    "stage": "probe", "status": "UNSUPPORTED",
                    "detail": reason}
                   for name, _, _ in RUNTIME_CASES]
    else:
        runtime = run_runtime_sanitizers(args, work, results, bin_path)
    ts = next((m for m in matrix if m["sanitizer"] == "thread"), None)
    if args.thread_cases <= 0:
        thread_runtime = []
        thread_control = {"status": "SKIPPED", "reason": "thread cases disabled"}
    elif ts is None or ts["status"] != "SUPPORTED":
        reason = "thread: " + (ts["reason"] if ts else "not probed")
        thread_runtime = [{"case": name, "stage": "probe",
                           "status": "UNSUPPORTED", "detail": reason}
                          for name, _, _ in THREAD_CASES[:args.thread_cases]]
        thread_control = {"status": "UNSUPPORTED", "reason": reason}
    else:
        thread_runtime = run_thread_sanitizers(
            work, bin_path, ts["status"], args.timeout)[:args.thread_cases]
        thread_control = thread_negative_control(work, bin_path, args.timeout)
    sanitized = None
    if args.sanitized_fuzzer:
        sanitized = run_sanitized_fuzzer(args, work, results)

    runtime_failed = sum(1 for r in runtime if r["status"] == "FAIL")
    runtime_passed = sum(1 for r in runtime if r["status"] == "PASS")
    thread_failed = sum(1 for r in thread_runtime if r["status"] == "FAIL")
    thread_passed = sum(1 for r in thread_runtime if r["status"] == "PASS")
    summary = {
        "cplus_bin": str(bin_path),
        "platform_probes": matrix,
        "asan_negative_control": control,
        "thread_negative_control": thread_control,
        "runtime_cases": runtime,
        "runtime_passed": runtime_passed,
        "runtime_failed": runtime_failed,
        "thread_cases": thread_runtime,
        "thread_passed": thread_passed,
        "thread_failed": thread_failed,
        "sanitized_compiler": sanitized,
        "seconds": round(time.time() - started, 2),
    }
    (results / "summary.json").write_text(json.dumps(summary, indent=2) + "\n")
    print("sanitizer platform support:")
    for row in matrix:
        print("  %-20s %s %s" % (row["sanitizer"], row["status"],
                                 row["reason"]))
    print("ASan negative control: %s %s"
          % (control["status"], control.get("reason", control.get("detail", ""))))
    for r in runtime:
        print("  %-18s %-6s %s" % (r["case"], r["status"], r["detail"]))
    if thread_runtime or thread_control["status"] != "SKIPPED":
        print("TSan negative control: %s %s"
              % (thread_control["status"],
                 thread_control.get("reason", thread_control.get("detail", ""))))
        for r in thread_runtime:
            print("  %-18s %-6s %s" % (r["case"], r["status"], r["detail"]))
    if sanitized:
        print("sanitized compiler: %s" % sanitized["status"])
        for t in sanitized.get("targets", []):
            print("  %-18s %-6s %s" % (t["target"], t["status"], t["detail"]))
    failed = runtime_failed > 0
    if control["status"] == "FAIL":
        failed = True
    if thread_failed > 0:
        failed = True
    if thread_control["status"] == "FAIL":
        failed = True
    if sanitized and sanitized["status"] != "PASS":
        failed = True
    print("sanitizer fuzz: %d runtime passed, %d failed, %d thread passed, "
          "%d thread failed, %.1fs"
          % (summary["runtime_passed"], runtime_failed, thread_passed,
             thread_failed, summary["seconds"]))
    if failed:
        return 1 if args.strict else 0
    return 0


if __name__ == "__main__":
    sys.exit(main())
