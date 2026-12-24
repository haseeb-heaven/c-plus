import assert from "node:assert/strict";
import { chmodSync, existsSync, mkdirSync, readFileSync, rmSync, writeFileSync } from "node:fs";
import http from "node:http";
import { once } from "node:events";
import os from "node:os";
import path from "node:path";
import { test } from "node:test";
import { fileURLToPath } from "node:url";
import { ArtifactStore } from "../src/artifacts.js";
import { defaultToolchain, loadConfig, REPO_ROOT } from "../src/config.js";
import { parseDiagnostics } from "../src/diagnostics.js";
import { classifyExecution, executeProgram } from "../src/executor.js";
import {
  classify,
  compilerArgs,
  readSanitizers,
  readToolchainVersion,
  toolchainInfo,
} from "../src/pipeline.js";
import { createServer, writeSafely } from "../src/server.js";
import { createService } from "../src/service.js";
import { killGroup, runToolchain } from "../src/toolchain.js";
import { assertRequest, validateRequest } from "../src/validate.js";

const here = path.dirname(fileURLToPath(import.meta.url));
const TOOLCHAIN = process.env.CPLUS_API_TOOLCHAIN ?? path.join(REPO_ROOT, "build", "c+");
const HAVE_TOOLCHAIN = existsSync(TOOLCHAIN);
const OUT = path.join(here, ".out");
const fixture = (name) => readFileSync(path.join(here, "fixtures", name), "utf8");
const sleep = (ms) => new Promise((resolve) => setTimeout(resolve, ms));

function request(overrides = {}) {
  return {
    source: { content: "int main(void) { return 0; }\n", filename: "main.cp" },
    options: { mode: "safe", opt: "debug", strict: false, sanitizers: [], defines: [], auto_runtime: false },
    limits: { wall_time_ms: 4000, cpu_time_ms: 2000, memory_mb: 256, process_count: 32, output_bytes: 65536 },
    emit: "executable",
    target: "native_host",
    stdin: "",
    args: [],
    ...overrides,
  };
}

async function withEnvAsync(vars, body) {
  const saved = {};
  for (const [key, value] of Object.entries(vars)) {
    saved[key] = process.env[key];
    if (value === undefined) delete process.env[key];
    else process.env[key] = value;
  }
  try {
    return await body();
  } finally {
    for (const [key, value] of Object.entries(saved)) {
      if (value === undefined) delete process.env[key];
      else process.env[key] = value;
    }
  }
}

function withEnv(vars, body) {
  const saved = {};
  for (const [key, value] of Object.entries(vars)) {
    saved[key] = process.env[key];
    if (value === undefined) delete process.env[key];
    else process.env[key] = value;
  }
  try {
    return body();
  } finally {
    for (const [key, value] of Object.entries(saved)) {
      if (value === undefined) delete process.env[key];
      else process.env[key] = value;
    }
  }
}

test("numeric environment overrides apply only when they parse", () => {
  withEnv({ CPLUS_API_PORT: "9999", CPLUS_API_MAX_JOBS: "3" }, () => {
    const config = loadConfig({});
    assert.equal(config.port, 9999);
    assert.equal(config.maxConcurrentJobs, 3);
  });
  withEnv({ CPLUS_API_PORT: "not-a-port", CPLUS_API_MAX_JOBS: "many" }, () => {
    const config = loadConfig({});
    assert.equal(config.port, 8080, "an unparseable port falls back to the default");
    assert.equal(config.maxConcurrentJobs, 2);
  });
  withEnv({ CPLUS_API_PORT: undefined, CPLUS_API_MAX_JOBS: undefined }, () => {
    const config = loadConfig({});
    assert.equal(config.port, 8080);
    assert.equal(config.maxConcurrentJobs, 2);
  });
});

test("artifact TTL and sweep interval follow the documented defaults and the environment", () => {
  withEnv({ CPLUS_API_ARTIFACT_TTL_SECONDS: undefined }, () => {
    const config = loadConfig({});
    assert.equal(config.artifactTtlMs, 600_000);
    assert.equal(config.sweepIntervalMs, 60_000);
  });
  withEnv({ CPLUS_API_ARTIFACT_TTL_SECONDS: "3" }, () => {
    const config = loadConfig({});
    assert.equal(config.artifactTtlMs, 3000);
    assert.equal(config.sweepIntervalMs, 3000);
  });
});

test("the toolchain defaults to the repository build and falls back to PATH", () => {
  assert.equal(defaultToolchain(REPO_ROOT), path.join(REPO_ROOT, "build", "c+"));
  const empty = path.join(os.tmpdir(), `cplus-no-build-${process.pid}`);
  mkdirSync(empty, { recursive: true });
  try {
    assert.equal(defaultToolchain(empty), "c+");
  } finally {
    rmSync(empty, { recursive: true, force: true });
  }
});

test("a public bind without keys or an execution choice is refused", () => {
  withEnv({ CPLUS_API_KEYS: undefined, CPLUS_API_EXECUTION: undefined, CPLUS_API_HOST: undefined }, () => {
    assert.throws(() => loadConfig({ host: "0.0.0.0", port: 0 }), /no CPLUS_API_KEYS configured/);
  });
  withEnv({ CPLUS_API_KEYS: "alpha", CPLUS_API_EXECUTION: undefined, CPLUS_API_HOST: undefined }, () => {
    assert.throws(() => loadConfig({ host: "0.0.0.0", port: 0 }), /explicit CPLUS_API_EXECUTION/);
  });
});

test("tap presence selects the default toolchain and a missing TMPDIR falls back to /tmp", () => {
  withEnv({ CPLUS_API_TOOLCHAIN: undefined, TMPDIR: undefined }, () => {
    const config = loadConfig({ port: 0 });
    assert.equal(config.toolchain, TOOLCHAIN === "c+" ? config.toolchain : defaultToolchain(REPO_ROOT));
    assert.ok(config.artifactDir.startsWith("/tmp/"), config.artifactDir);
  });
});

test("every diagnostic shape the driver renders is parsed deliberately", () => {
  const stderr = [
    "main.cp:4:12: error: [CPLUS-SAFE-BOUNDS] constant array index 5 is out of bounds for array of size 4",
    "help: reduce the index",
    "main.cp:7: error: no column on this one",
    "artifact.lowered.c:9:5: warning: unused variable 'x'",
    "main.cp:1:1: note: attached to the diagnostic before it",
    "error: driver level refusal",
    "main.cp: note: a file-only disclosure",
    "  int a[4]; a[5] = 1;",
    "not a diagnostic at all",
    "help: an orphan help line",
  ].join("\n");
  const parsed = parseDiagnostics(stderr);
  const [bounds, noColumn, warning] = parsed.diagnostics;
  assert.equal(bounds.code, "CPLUS-SAFE-BOUNDS");
  assert.equal(bounds.help, "reduce the index");
  assert.equal(noColumn.line, 7);
  assert.equal(noColumn.column, null);
  assert.equal(warning.severity, "warning");
  assert.equal(warning.origin, "backend");
  assert.equal(parsed.diagnostics[2].notes.length, 1);
  const driver = parsed.diagnostics.find((diagnostic) => diagnostic.origin === "driver");
  assert.ok(driver, "an unlocated error is attributed to the driver");
  assert.equal(driver.file, null);
  const disclosure = parsed.diagnostics.flatMap((diagnostic) => diagnostic.notes).find((note) => note.message === "a file-only disclosure");
  assert.ok(disclosure, "a file-only note attaches to the preceding diagnostic");
  assert.equal(disclosure.file, "main.cp", "a file-only note keeps its file");
  assert.equal(disclosure.line, null);
  assert.deepEqual(parsed.unparsed, ["not a diagnostic at all"], "only the unparsable line is preserved");
  assert.equal(driver.help, "an orphan help line", "a trailing help line attaches to the last diagnostic");
  assert.equal(parsed.hadError, true);
});

test("help lines attach only when a diagnostic precedes them", () => {
  const parsed = parseDiagnostics("help: nothing to attach to\n");
  assert.equal(parsed.diagnostics.length, 0);
  assert.deepEqual(parsed.unparsed, ["help: nothing to attach to"]);
});

test("compilerArgs emits exactly the documented flags", () => {
  const base = request({ options: { mode: "safe", opt: "debug", strict: false, sanitizers: [], defines: [], auto_runtime: false } });
  const plan = { command: "build", outputPath: "/w/out", loweredPath: null };
  assert.deepEqual(compilerArgs({ request: base, filename: "main.cp", ...plan }), ["build", "main.cp", "-o", "/w/out"]);

  const every = request({
    options: { mode: "legacy_c", opt: "release", strict: false, sanitizers: ["undefined"], defines: ["A", "B=2"], auto_runtime: true },
  });
  assert.deepEqual(compilerArgs({ request: every, filename: "main.cp", ...plan }), [
    "build",
    "main.cp",
    "--legacy-c",
    "--release",
    "--auto-runtime",
    "--sanitize=undefined",
    "-DA",
    "-DB=2",
    "-o",
    "/w/out",
  ]);

  // Warnings are fatal by default, so only the opt-out carries a flag and a
  // redundant -Werror is never added.
  const relaxed = request({
    options: { mode: "safe", opt: "debug", strict: false, sanitizers: [], defines: [], auto_runtime: false, warnings_as_errors: false },
  });
  assert.deepEqual(compilerArgs({ request: relaxed, filename: "main.cp", ...plan }), ["build", "main.cp", "--no-werror", "-o", "/w/out"]);

  assert.deepEqual(
    compilerArgs({ request: request({ emit: "object" }), filename: "m.cp", command: "build", outputPath: "/w/o", loweredPath: null }),
    ["build", "m.cp", "-c", "-o", "/w/o"],
  );
  assert.deepEqual(
    compilerArgs({ request: request({ emit: "assembly" }), filename: "m.cp", command: "build", outputPath: "/w/o", loweredPath: null }),
    ["build", "m.cp", "-S", "-o", "/w/o"],
  );
  assert.deepEqual(
    compilerArgs({ request: request({ emit: "lowered_c" }), filename: "m.cp", command: "check", outputPath: null, loweredPath: "/w/l.c" }),
    ["check", "m.cp", "--emit-c", "/w/l.c"],
  );
});

test("classify maps every driver failure to the documented status", () => {
  const clean = { code: 0, signal: null, timedOut: false, aborted: false, outputExceeded: false, stderr: "" };
  assert.equal(classify({ ...clean, aborted: true }, parseDiagnostics("")).status, "CANCELLED");
  assert.equal(classify({ ...clean, outputExceeded: true }, parseDiagnostics("")).reason, "output_limit_exceeded");
  assert.equal(classify({ ...clean, code: 1, stderr: "noise" }, parseDiagnostics("noise")).reason, "unclassified_failure");

  const infrastructure = [
    "error: cannot create a unique temporary source file",
    "error: cannot read '/tmp/x.c'",
    "error: cannot write temporary file",
    "error: cannot write '/tmp/out'",
    "error: cannot locate the C+ source tree",
    "error: failed to execute /usr/bin/clang",
    "error: permission denied while lowering",
  ];
  for (const text of infrastructure) {
    const outcome = classify({ ...clean, code: 1, stderr: text }, parseDiagnostics(text));
    assert.equal(outcome.status, "INFRASTRUCTURE", text);
    assert.equal(outcome.reason, "toolchain_io_failure");
  }

  const combinations = "error: unsupported sanitizer combination: thread with legacy_c\n";
  const conflict = classify({ ...clean, code: 1, stderr: combinations }, parseDiagnostics(combinations));
  assert.equal(conflict.status, "UNSUPPORTED");
  assert.equal(conflict.reason, "documented_flag_conflict");

  const refusal = "error: unknown option --frobnicate\n";
  const refused = classify({ ...clean, code: 1, stderr: refusal }, parseDiagnostics(refusal));
  assert.equal(refused.reason, "toolchain_refused_request");
});

test("toolchainInfo degrades to a named unknown instead of inventing a version", () => {
  assert.equal(toolchainInfo(null).compiler.version, "C+ unknown");
  assert.equal(toolchainInfo("").compiler.version, "C+ unknown");
  assert.equal(toolchainInfo("C+ 1.2.3\nLanguage: C+").compiler.version, "C+ 1.2.3");
  withEnv({ CPLUS_API_GIT_SHA: "deadbeef" }, () => {
    assert.equal(toolchainInfo("C+ 1.2.3").compiler.git_sha, "deadbeef");
  });
  withEnv({ CPLUS_API_GIT_SHA: undefined }, () => {
    assert.equal(toolchainInfo("C+ 1.2.3").compiler.git_sha, null);
  });
});

test("toolchainInfo reads the compiler's JSON build identity before falling back to text", () => {
  const json = JSON.stringify({
    schema: "cplus.version/1",
    compiler_version: "0.3.3-alpha",
    language_version: "0.3.3-alpha",
    target_triple: "arm64-apple-darwin",
    git_sha: "2cb5ca7e",
    build_id: "0.3.3-alpha+2cb5ca7e",
  });
  const info = toolchainInfo(json);
  assert.equal(info.compiler.version, "C+ 0.3.3-alpha");
  assert.equal(info.compiler.language_version, "C+ 0.3.3-alpha");
  assert.equal(info.compiler.git_sha, "2cb5ca7e");
  assert.equal(info.compiler.build_id, "0.3.3-alpha+2cb5ca7e");
  assert.equal(info.api_version, "1.0.0");
  withEnv({ CPLUS_API_GIT_SHA: "deadbeef" }, () => {
    const unversioned = toolchainInfo(
      JSON.stringify({ schema: "cplus.version/1", compiler_version: "0.3.3-alpha", language_version: "0.3.3-alpha", git_sha: null, build_id: null }),
    );
    assert.equal(unversioned.compiler.git_sha, "deadbeef");
    assert.equal(unversioned.compiler.build_id, null);
  });
  assert.equal(toolchainInfo("{not json").compiler.version, "{not json");
});

test("the toolchain version reader accepts a JSON-aware binary and an older text-only one", async () => {
  mkdirSync(OUT, { recursive: true });
  const jsonStub = path.join(OUT, `version-json-${process.pid}.sh`);
  writeFileSync(
    jsonStub,
    "#!/bin/sh\nprintf '%s\\n' '{\"schema\":\"cplus.version/1\",\"compiler_version\":\"0.3.3-alpha\",\"language_version\":\"0.3.3-alpha\",\"git_sha\":\"2cb5ca7e\",\"build_id\":\"0.3.3-alpha+2cb5ca7e\"}'\n",
    { mode: 0o755 },
  );
  const info = await readToolchainVersion({ toolchain: jsonStub });
  assert.equal(info.compiler.version, "C+ 0.3.3-alpha");
  assert.equal(info.compiler.git_sha, "2cb5ca7e");

  const textStub = path.join(OUT, `version-text-${process.pid}.sh`);
  writeFileSync(textStub, "#!/bin/sh\nprintf 'C+ 9.9.9\\nLanguage: C+\\n'\n", { mode: 0o755 });
  assert.equal((await readToolchainVersion({ toolchain: textStub })).compiler.version, "C+ 9.9.9");
});

test("the toolchain version reader rejects a toolchain that cannot answer", async () => {
  const stub = path.join(OUT, `version-stub-${process.pid}.sh`);
  mkdirSync(OUT, { recursive: true });
  writeFileSync(stub, "#!/bin/sh\nexit 7\n", { mode: 0o755 });
  await assert.rejects(readToolchainVersion({ toolchain: stub }), /failed with code 7/);
});

test("toolchain readers fall back to /tmp when TMPDIR is unset", async () => {
  const stub = path.join(OUT, `tmpdir-stub-${process.pid}.sh`);
  mkdirSync(OUT, { recursive: true });
  writeFileSync(stub, "#!/bin/sh\nif [ \"$1\" = --version ]; then echo 'C+ 9.9.9'; else echo 'supported sanitizers: address'; fi\n", { mode: 0o755 });
  await withEnvAsync({ TMPDIR: undefined }, async () => {
    assert.equal((await readToolchainVersion({ toolchain: stub })).compiler.version, "C+ 9.9.9");
    assert.deepEqual(await readSanitizers({ toolchain: stub }), ["address"]);
  });
});

test("sanitizer discovery returns only the names the service recognises", async () => {
  mkdirSync(OUT, { recursive: true });
  const listing = path.join(OUT, `sanitizers-${process.pid}.sh`);
  writeFileSync(listing, "#!/bin/sh\nprintf 'supported sanitizers: address, undefined, bogus\\n'\n", { mode: 0o755 });
  assert.deepEqual(await readSanitizers({ toolchain: listing }), ["address", "undefined"]);

  const silent = path.join(OUT, `sanitizers-silent-${process.pid}.sh`);
  writeFileSync(silent, "#!/bin/sh\nprintf 'nothing useful\\n'\n", { mode: 0o755 });
  assert.deepEqual(await readSanitizers({ toolchain: silent }), []);
});

test("a dead process group and a dead child are both tolerated", () => {
  const calls = [];
  killGroup({ pid: 2 ** 30, kill: (signal) => calls.push(signal) }, "SIGTERM");
  assert.deepEqual(calls, ["SIGTERM"], "the fallback signals the child when the group is gone");

  const throwing = {
    pid: 2 ** 30,
    kill: () => {
      throw new Error("already gone");
    },
  };
  assert.doesNotThrow(() => killGroup(throwing, "SIGKILL"), "a child that rejects a signal must not crash the timer");
});

test("a spawn that cannot start rejects instead of throwing", async () => {
  await assert.rejects(
    runToolchain({ executable: "/nonexistent/c+", args: [], cwd: os.tmpdir(), timeoutMs: 1000, maxOutputBytes: 1024 }),
    /ENOENT/,
  );
});

test("a worker launched without a limit wrapper reports its own spawn failure", async () => {
  // With no shell keyword supported there is nothing to wrap, so the program is
  // spawned directly and its absence is the child's `error` event rather than a
  // pre-flight check. Both paths must reject, never hang or throw.
  await assert.rejects(
    runToolchain({
      executable: "/nonexistent/c+",
      args: [],
      cwd: os.tmpdir(),
      timeoutMs: 1000,
      maxOutputBytes: 1024,
      cpuTimeSec: 1,
      limitSupport: new Set(),
    }),
    /ENOENT/,
  );
});

test("stdin is delivered to the child and closed", async () => {
  const run = await runToolchain({
    executable: "/bin/cat",
    args: [],
    cwd: os.tmpdir(),
    timeoutMs: 5000,
    maxOutputBytes: 4096,
    stdin: "hello\n",
  });
  assert.equal(run.code, 0);
  assert.equal(run.stdout, "hello\n");
});

test("a child that exits while stdin is still being written is not an error", async () => {
  const run = await runToolchain({
    executable: "/bin/sh",
    args: ["-c", "exit 0"],
    cwd: os.tmpdir(),
    timeoutMs: 5000,
    maxOutputBytes: 4096,
    stdin: "x".repeat(200_000),
  });
  assert.equal(run.code, 0);
});

test("stderr past the cap is truncated and stops the child", async () => {
  const run = await runToolchain({
    executable: "/bin/sh",
    args: ["-c", "head -c 400000 /dev/zero >&2"],
    cwd: os.tmpdir(),
    timeoutMs: 5000,
    maxOutputBytes: 1024,
  });
  assert.equal(run.stderrTruncated, true);
  assert.equal(run.outputExceeded, true);
  assert.equal(Buffer.byteLength(run.stderr), 1024);
  assert.equal(run.stdout, "");
});

test("a combined budget stops whichever stream is chatty", async () => {
  const run = await runToolchain({
    executable: "/bin/sh",
    args: ["-c", "head -c 800 /dev/zero; head -c 800 /dev/zero >&2"],
    cwd: os.tmpdir(),
    timeoutMs: 5000,
    maxOutputBytes: 1024,
    combinedOutput: true,
  });
  assert.equal(run.outputExceeded, true);
  assert.ok(Buffer.byteLength(run.stdout) + Buffer.byteLength(run.stderr) <= 1024);
});

test("a keyboard-interrupt style abort settles as aborted, not as a crash", async () => {
  const controller = new AbortController();
  const pending = runToolchain({
    executable: "/bin/sh",
    args: ["-c", "sleep 5"],
    cwd: os.tmpdir(),
    timeoutMs: 10_000,
    maxOutputBytes: 1024,
    signal: controller.signal,
  });
  setTimeout(() => controller.abort(), 30);
  const run = await pending;
  assert.equal(run.aborted, true);
});

test("executeProgram runs a program and reports its streams", async () => {
  mkdirSync(OUT, { recursive: true });
  const program = path.join(OUT, `echo-${process.pid}.sh`);
  writeFileSync(program, "#!/bin/sh\nprintf 'out:%s\\n' \"$1\"\n", { mode: 0o700 });
  const outcome = await executeProgram({
    programPath: program,
    cwd: OUT,
    argv: ["value"],
    stdin: "",
    timeoutMs: 5000,
    cpuTimeMs: null,
    outputBytes: 4096,
    signal: undefined,
  });
  assert.equal(outcome.status, "EXITED");
  assert.equal(outcome.exit_code, 0);
  assert.equal(outcome.stdout, "out:value\n");
});

test("an artifact of an unknown kind falls back to the generic media type", () => {
  const dir = path.join(os.tmpdir(), `cplus-kind-${process.pid}`);
  const store = new ArtifactStore({ dir, ttlMs: 60_000 });
  try {
    const entry = store.put({ bytes: Buffer.from("x"), kind: "custom", target: "native_host" });
    assert.equal(entry.media_type, "application/octet-stream");
    store.discard("0".repeat(32));
    store.discard(entry.artifact_id);
    assert.equal(store.get(entry.artifact_id).status, "missing");
  } finally {
    store.close();
  }
});

test("every field-level rejection names its pointer", () => {
  const cases = [
    [{}, "/source"],
    [{ source: 7 }, "/source"],
    [{ source: { content: "x", extra: 1 } }, "/source/extra"],
    [{ source: { content: 1 } }, "/source/content"],
    [{ source: { content: "x", filename: "-bad" } }, "/source/filename"],
    [{ source: { content: "x" }, options: 1 }, "/options"],
    [{ source: { content: "x" }, options: { mode: "safe", weird: 1 } }, "/options/weird"],
    [{ source: { content: "x" }, options: { mode: "nope" } }, "/options/mode"],
    [{ source: { content: "x" }, options: { mode: "safe", opt: "nope" } }, "/options/opt"],
    [{ source: { content: "x" }, options: { mode: "safe", strict: 1 } }, "/options/strict"],
    [{ source: { content: "x" }, options: { mode: "safe", auto_runtime: 1 } }, "/options/auto_runtime"],
    [{ source: { content: "x" }, options: { mode: "safe", sanitizers: 1 } }, "/options/sanitizers"],
    [{ source: { content: "x" }, options: { mode: "safe", sanitizers: ["a", "b", "c", "d", "e"] } }, "/options/sanitizers"],
    [{ source: { content: "x" }, options: { mode: "safe", sanitizers: ["bogus"] } }, "/options/sanitizers/0"],
    [{ source: { content: "x" }, options: { mode: "safe", sanitizers: ["address", "address"] } }, "/options/sanitizers"],
    [{ source: { content: "x" }, options: { mode: "safe", defines: 1 } }, "/options/defines"],
    [{ source: { content: "x" }, options: { mode: "safe", defines: Array.from({ length: 65 }, (_, i) => `D${i}`) } }, "/options/defines"],
    [{ source: { content: "x" }, options: { mode: "safe", defines: ["-x"] } }, "/options/defines/0"],
    [{ source: { content: "x" }, options: { mode: "safe" }, target: "mips" }, "/target"],
    [{ source: { content: "x" }, options: { mode: "safe" }, limits: 5 }, "/limits"],
    [{ source: { content: "x" }, options: { mode: "safe" }, limits: { bogus: 1 } }, "/limits/bogus"],
    [{ source: { content: "x" }, options: { mode: "safe" }, limits: { wall_time_ms: 1.5 } }, "/limits/wall_time_ms"],
    [{ source: { content: "x" }, options: { mode: "safe" }, limits: { wall_time_ms: 1 } }, "/limits/wall_time_ms"],
    [{ source: { content: "x" }, options: { mode: "safe" }, limits: { cpu_time_ms: 1 } }, "/limits/cpu_time_ms"],
  ];
  for (const [body, expected] of cases) {
    const result = validateRequest("check", body);
    assert.equal(result.ok, false, JSON.stringify(body));
    if (expected === null) continue;
    assert.ok(
      result.errors.some((error) => error.location === expected),
      `${expected} missing for ${JSON.stringify(body)}: ${JSON.stringify(result.errors)}`,
    );
  }

  const emitCases = [
    [{ source: { content: "x" }, options: { mode: "safe" }, emit: "preprocessed" }, "/emit"],
    [{ source: { content: "x" }, options: { mode: "safe" }, stdin: "a" }, "/stdin"],
  ];
  const unknownEmit = validateRequest("compile", { source: { content: "x" }, options: { mode: "safe" }, emit: "mystery" });
  assert.ok(
    unknownEmit.errors.some((error) => error.location === "/emit"),
    `an unknown emission kind is rejected: ${JSON.stringify(unknownEmit.errors)}`,
  );
  for (const [body, expected] of emitCases) {
    const result = validateRequest(body.u === "run" ? "run" : "check", body);
    assert.ok(result.errors.some((error) => error.location === expected), expected);
  }

  const runCases = [
    [{ source: { content: "x" }, options: { mode: "safe" }, stdin: 5 }, "/stdin"],
    [{ source: { content: "x" }, options: { mode: "safe" }, stdin: "y".repeat(70_000) }, "/stdin"],
    [{ source: { content: "x" }, options: { mode: "safe" }, args: "nope" }, "/args"],
    [{ source: { content: "x" }, options: { mode: "safe" }, args: new Array(17).fill("a") }, "/args"],
    [{ source: { content: "x" }, options: { mode: "safe" }, args: [5] }, "/args/0"],
  ];
  for (const [body, expected] of runCases) {
    const result = validateRequest("run", body);
    assert.ok(result.errors.some((error) => error.location === expected), `${expected}: ${JSON.stringify(result.errors)}`);
  }

  const emptyLimits = validateRequest("check", { source: { content: "x" }, options: { mode: "safe", strict: true }, limits: {} });
  assert.equal(emptyLimits.ok, true, "strict with safe mode and an empty limits object is valid");
  assert.deepEqual(emptyLimits.request.limits, { wall_time_ms: 4000, cpu_time_ms: 2000, memory_mb: 256, process_count: 32, output_bytes: 65536 });

  const accepted = validateRequest("run", { source: { content: "x" }, options: { mode: "safe" }, stdin: "hi", args: ["a"] });
  assert.equal(accepted.ok, true);
  assert.equal(accepted.request.stdin, "hi");
  assert.deepEqual(accepted.request.args, ["a"]);
});

test("a request that is only too big is a 413 with its field pointer", () => {
  assert.throws(
    () => assertRequest("check", { source: { content: "x".repeat(1024 * 1024 + 1) }, options: { mode: "safe" } }),
    (error) => error.status === 413 && error.errors.some((entry) => entry.location === "/source/content"),
  );
  assert.throws(
    () => assertRequest("run", { source: { content: "x" }, options: { mode: "safe" }, stdin: "y".repeat(64 * 1024 + 1) }),
    (error) => error.status === 413 && error.errors.some((entry) => entry.location === "/stdin"),
  );
});

test("writeSafely swallows a write that cannot happen", () => {
  const destroyed = { writableEnded: false, destroyed: true, writeHead: () => assert.fail("must not write") };
  assert.doesNotThrow(() => writeSafely(destroyed, 200, "x", {}));

  const finished = { writableEnded: true, destroyed: false, writeHead: () => assert.fail("must not write") };
  assert.doesNotThrow(() => writeSafely(finished, 200, "x", {}));

  const broken = {
    writableEnded: false,
    destroyed: false,
    writeHead: () => {
      throw new Error("socket closed");
    },
    destroy: () => {},
  };
  assert.doesNotThrow(() => writeSafely(broken, 200, "x", {}), "a failed response write must not throw into the handler");
});
