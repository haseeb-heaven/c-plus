import assert from "node:assert/strict";
import { spawn, spawnSync } from "node:child_process";
import { createHash } from "node:crypto";
import http from "node:http";
import { existsSync, mkdirSync, readFileSync, writeFileSync } from "node:fs";
import path from "node:path";
import { after, before, describe, test } from "node:test";
import { fileURLToPath } from "node:url";

const here = path.dirname(fileURLToPath(import.meta.url));
const SERVICE_DIR = path.resolve(here, "..");
const REPO_ROOT = path.resolve(SERVICE_DIR, "../..");
const SERVICE_BIN = path.join(SERVICE_DIR, "bin", "cplus-api.js");
const TOOLCHAIN = process.env.CPLUS_API_TOOLCHAIN ?? path.join(REPO_ROOT, "build", "c+");
const HAVE_TOOLCHAIN = existsSync(TOOLCHAIN);
const OUT = path.join(here, ".out");

function fixture(name) {
  return readFileSync(path.join(here, "fixtures", name), "utf8");
}

function unit(content, filename = "main.cp") {
  return { source: { content, filename } };
}

function json(body, extra = {}) {
  return { headers: { "content-type": "application/json" }, body: JSON.stringify(body), ...extra };
}

/**
 * Each suite drives a real `bin/cplus-api.js` child process over HTTP: the
 * server, its config parsing, its worker semaphore and its artifact store are
 * the ones under test, not an in-process handler.
 */
async function startServer({ env = {}, args = [], toolchain = TOOLCHAIN } = {}) {
  const child = spawn(process.execPath, [SERVICE_BIN, "--port", "0", "--toolchain", toolchain, ...args], {
    cwd: SERVICE_DIR,
    env: { ...process.env, CPLUS_API_KEYS: "", ...env },
    stdio: ["ignore", "pipe", "pipe"],
  });
  let stdout = "";
  let stderr = "";
  child.stdout.on("data", (chunk) => {
    stdout += chunk;
  });
  child.stderr.on("data", (chunk) => {
    stderr += chunk;
  });

  const base = await new Promise((resolve, reject) => {
    const timer = setTimeout(() => reject(new Error(`server did not listen in time:\n${stdout}${stderr}`)), 20_000);
    const poll = setInterval(() => {
      const match = /listening on http:\/\/[\d.]+:(\d+)/.exec(stdout);
      if (!match) return;
      clearInterval(poll);
      clearTimeout(timer);
      resolve(`http://127.0.0.1:${match[1]}`);
    }, 10);
    child.once("exit", (code) => {
      clearInterval(poll);
      clearTimeout(timer);
      reject(new Error(`server exited with ${code}: ${stderr}`));
    });
  });

  return {
    base,
    child,
    stderr: () => stderr,
    stop: () =>
      new Promise((resolve) => {
        if (child.exitCode !== null) return resolve();
        const kill = setTimeout(() => child.kill("SIGKILL"), 3000);
        child.once("exit", () => {
          clearTimeout(kill);
          resolve();
        });
        child.kill("SIGTERM");
      }),
  };
}

async function call(base, method, pathname, options = {}) {
  const response = await fetch(base + pathname, {
    method,
    headers: { "content-type": "application/json", ...(options.headers ?? {}) },
    body: options.body,
    signal: options.signal,
  });
  const text = await response.text();
  let parsed = null;
  try {
    parsed = JSON.parse(text);
  } catch {
    parsed = null;
  }
  return { status: response.status, headers: response.headers, json: parsed, text };
}

async function getJson(base, pathname, headers = {}) {
  return call(base, "GET", pathname, { headers });
}

async function postJson(base, pathname, body, headers = {}) {
  return call(base, "POST", pathname, { headers, body: JSON.stringify(body) });
}

function sha256(bytes) {
  return createHash("sha256").update(bytes).digest("hex");
}

function sleep(ms) {
  return new Promise((resolve) => setTimeout(resolve, ms));
}

/**
 * Send a request and drop the TCP connection after `afterMs`. `fetch`'s abort
 * only stops the caller from waiting: undici keeps the socket, so the server
 * never sees a disconnect. Destroying a raw request does reach it, which is the
 * only honest way to test cancellation.
 */
function postAndDisconnect(base, pathname, body, afterMs) {
  const url = new URL(base + pathname);
  const payload = Buffer.from(JSON.stringify(body));
  return new Promise((resolve, reject) => {
    const request = http.request({
      hostname: url.hostname,
      port: url.port,
      path: url.pathname,
      method: "POST",
      headers: { "content-type": "application/json", "content-length": payload.length },
    });
    request.on("error", (error) => {
      if (error.code === "ECONNRESET" || error.code === "EPIPE") resolve("disconnected");
      else reject(error);
    });
    request.on("response", (response) => response.resume());
    request.end(payload);
    setTimeout(() => {
      request.destroy();
      resolve("disconnected");
    }, afterMs);
  });
}

describe("e2e: server lifecycle, version and health", { skip: HAVE_TOOLCHAIN ? false : `no toolchain at ${TOOLCHAIN}` }, () => {
  let server;

  before(async () => {
    mkdirSync(OUT, { recursive: true });
    server = await startServer();
  });

  after(async () => {
    await server.stop();
  });

  test("GET /v1/version advertises exactly what this build can do", async () => {
    const response = await getJson(server.base, "/v1/version");
    assert.equal(response.status, 200);
    assert.equal(response.json.api.prefix, "/v1");
    assert.match(response.json.compiler.compiler.version, /^C\+\s?\d/);
    assert.deepEqual(response.json.capabilities.targets, ["native_host"]);
    assert.deepEqual(response.json.capabilities.emit_kinds, ["executable", "object", "lowered_c", "assembly"]);
    assert.deepEqual(response.json.capabilities.modes, ["safe", "legacy_c"]);
    assert.deepEqual(response.json.capabilities.optimizations, ["debug", "release"]);
    assert.deepEqual(response.json.capabilities.execution.runnable_targets, ["native_host"]);
    const executionCapability = response.json.capabilities.execution;
    assert.ok(["sandboxed", "bounded_child_process"].includes(executionCapability.native));
    if (executionCapability.native === "sandboxed") {
      assert.equal(executionCapability.isolation, "linux_userns_mountns_netns_seccomp_rlimits");
    } else {
      assert.equal(executionCapability.isolation, "process_group_rlimits");
    }
    assert.ok(response.json.capabilities.execution.enforced_limits.includes("wall_time_ms"));
    assert.ok(response.json.capabilities.execution.enforced_limits.includes("memory_mb"));
    assert.ok(response.json.capabilities.execution.enforced_limits.includes("process_count"));
    assert.deepEqual(response.json.capabilities.execution.unenforced_limits, []);
    assert.equal(response.json.limits.source_bytes, 1024 * 1024);
    assert.equal(response.json.limits.stdin_bytes, 64 * 1024);
    assert.match(response.headers.get("x-request-id"), /^req_[0-9a-f]{26}$/);
  });

  test("GET /v1/health reports worker counters and the sandbox posture it really has", async () => {
    const response = await getJson(server.base, "/v1/health");
    assert.equal(response.status, 200);
    assert.equal(response.json.status, "ok");
    const checks = Object.fromEntries(response.json.checks.map((check) => [check.name, check]));
    assert.equal(checks.toolchain.status, "ok");
    assert.equal(checks.artifact_store.status, "ok");
    assert.equal(checks.compile_workers.status, "ok");
    assert.match(checks.compile_workers.detail, /^0\/\d+ busy, 0 queued$/);
    if (response.json.checks.find((check) => check.name === "execution_sandbox").status === "ok") {
      assert.match(checks.execution_sandbox.detail, /namespaces, seccomp/);
    } else {
      assert.equal(checks.execution_sandbox.status, "degraded");
      assert.match(checks.execution_sandbox.detail, /filesystem and network are not denied/);
    }
    assert.equal(response.json.queue.depth, 0);
    assert.equal(response.json.api_version, "1.0.0");
  });

  test("a client request id is echoed when well formed and rejected when malformed", async () => {
    const echoed = await getJson(server.base, "/v1/version", { "x-request-id": "client.request-1" });
    assert.equal(echoed.status, 200);
    assert.equal(echoed.headers.get("x-request-id"), "client.request-1");

    const rejected = await getJson(server.base, "/v1/version", { "x-request-id": "short" });
    assert.equal(rejected.status, 400);
    assert.equal(rejected.json.type, "urn:cplus:problem:invalid-request-id");
  });
});

describe("e2e: check verdicts stay distinct", { skip: HAVE_TOOLCHAIN ? false : `no toolchain at ${TOOLCHAIN}` }, () => {
  let server;

  before(async () => {
    server = await startServer();
  });

  after(async () => {
    await server.stop();
  });

  test("PASS: a clean program is a verdict with no diagnostics", async () => {
    const response = await postJson(server.base, "/v1/check", { ...unit(fixture("ok.cp")), options: { mode: "safe" } });
    assert.equal(response.status, 200);
    assert.equal(response.json.status, "PASS");
    assert.deepEqual(response.json.diagnostics, []);
    assert.equal(response.json.safety.memory_safety_checked, true);
    assert.equal(response.json.safety.legacy_c, false);
  });

  test("FAIL: a located C+ error carries code, file, line and help", async () => {
    const response = await postJson(server.base, "/v1/check", { ...unit(fixture("bounds.cp")), options: { mode: "safe" } });
    assert.equal(response.status, 200);
    assert.equal(response.json.status, "FAIL");
    const errors = response.json.diagnostics.filter((diagnostic) => diagnostic.severity === "error");
    assert.ok(errors.length > 0);
    const bounds = errors.find((diagnostic) => diagnostic.code && diagnostic.code.startsWith("CPLUS-"));
    assert.ok(bounds, `expected a CPLUS- code, saw ${JSON.stringify(errors)}`);
    assert.equal(bounds.origin, "cplus_frontend");
    assert.equal(bounds.file, "main.cp");
    assert.equal(bounds.line, 3);
    assert.ok(bounds.message.length > 0);
    assert.ok(bounds.help === null || typeof bounds.help === "string");
  });

  test("a requested sanitizer is either built or refused, never a FAIL", async (t) => {
    // Whether `address` can be linked is a property of the host's C library, not
    // the service: darwin refuses it, linux with libasan accepts it. The
    // contract is the same either way, so the test asserts the contract and
    // records which side of it this host fell on.
    const response = await postJson(server.base, "/v1/compile", {
      ...unit(fixture("ok.cp")),
      options: { mode: "safe", sanitizers: ["address"] },
      limits: { wall_time_ms: 10_000 },
    });
    assert.equal(response.status, 200);
    t.diagnostic(`sanitizer address on ${process.platform}: ${response.json.status}`);
    assert.ok(
      ["PASS", "UNSUPPORTED"].includes(response.json.status),
      `a sanitizer is built or refused, never a verdict on the program: ${response.json.status} ${response.json.reason}`,
    );
    if (response.json.status === "UNSUPPORTED") {
      assert.equal(response.json.reason, "sanitizer_unavailable_on_host");
      assert.equal(response.json.artifact, null);
      assert.equal(response.json.safety.memory_safety_checked, false);
      assert.ok(
        response.json.diagnostics.every((diagnostic) => diagnostic.origin === "driver"),
        `a capability refusal must not carry source diagnostics: ${JSON.stringify(response.json.diagnostics)}`,
      );
    } else {
      assert.equal(response.json.reason, null);
      assert.equal(response.json.artifact.kind, "executable");
      assert.ok(response.json.diagnostics.length === 0, JSON.stringify(response.json.diagnostics));
    }
  });

  test("UNKNOWN: a wall-clock budget that expires is not a verdict about the program", async () => {
    // A 100 ms budget against a unit whose analysis takes ~1 s here and more on
    // a slow runner. The old fixture was a 74-byte program that a fast host
    // checks inside 100 ms, which made this test measure the machine rather
    // than the budget. The companion request below proves the unit is otherwise
    // checkable, so UNKNOWN is attributable to the budget alone.
    const heavy = Array.from(
      { length: 100 },
      (_, index) => `int f${index}(int a, int b) { int t = a * ${index + 1}; if (t > b) { t -= b; } return t + a - b; }`,
    ).join("\n");
    const unitHeavy = unit(`${heavy}\nint main(void) { return 0; }\n`);
    const response = await postJson(server.base, "/v1/check", {
      ...unitHeavy,
      options: { mode: "safe" },
      limits: { wall_time_ms: 100 },
    });
    assert.equal(response.status, 200);
    assert.equal(response.json.status, "UNKNOWN");
    assert.equal(response.json.reason, "analysis_budget_exhausted");
    assert.equal(response.json.safety.limits_only, true);
    assert.equal(response.json.safety.memory_safety_checked, false);

    const sameUnitWithBudget = await postJson(server.base, "/v1/check", {
      ...unitHeavy,
      options: { mode: "safe" },
      limits: { wall_time_ms: 10_000 },
    });
    assert.equal(sameUnitWithBudget.json.status, "PASS", "the same unit must be checkable with the contract's maximum budget");
  });

  test("UNKNOWN: an output cap is reported as such and the log is bounded", async () => {
    const noisy = Array.from({ length: 80 }, (_, index) => `int f${index}(void) { return missing_${index}; }`).join("\n");
    const response = await postJson(server.base, "/v1/check", {
      ...unit(noisy + "\n"),
      options: { mode: "safe" },
      limits: { output_bytes: 1024 },
    });
    assert.equal(response.status, 200);
    assert.equal(response.json.status, "UNKNOWN");
    assert.equal(response.json.reason, "output_limit_exceeded");
    assert.equal(response.json.backend_log_truncated, true);
    assert.ok(response.json.backend_log.length <= 1024, `backend_log was ${response.json.backend_log.length} bytes`);
  });

  test("UNSUPPORTED: a target this deployment cannot build is refused, not failed", async () => {
    const response = await postJson(server.base, "/v1/compile", {
      ...unit(fixture("ok.cp")),
      options: { mode: "safe" },
      target: "wasm32-wasi",
    });
    assert.equal(response.status, 200);
    assert.equal(response.json.status, "UNSUPPORTED");
    assert.equal(response.json.reason, "target_unavailable");
  });

  test("mode reaches the toolchain: the same program passes legacy_c and fails safe", async () => {
    const safe = await postJson(server.base, "/v1/check", { ...unit(fixture("bounds.cp")), options: { mode: "safe" } });
    const legacy = await postJson(server.base, "/v1/check", { ...unit(fixture("bounds.cp")), options: { mode: "legacy_c" } });
    assert.equal(safe.json.status, "FAIL");
    assert.equal(legacy.json.status, "PASS");
    assert.equal(legacy.json.safety.legacy_c, true);
    assert.equal(legacy.json.safety.memory_safety_checked, false);
  });
});

describe("e2e: compile emissions and artifacts", { skip: HAVE_TOOLCHAIN ? false : `no toolchain at ${TOOLCHAIN}` }, () => {
  let server;
  let shortTtl;

  before(async () => {
    server = await startServer();
    shortTtl = await startServer({ env: { CPLUS_API_ARTIFACT_TTL_SECONDS: "1" } });
  });

  after(async () => {
    await server.stop();
    await shortTtl.stop();
  });

  test("executable: PASS returns a downloadable artifact whose digest matches the bytes", async () => {
    const response = await postJson(server.base, "/v1/compile", { ...unit(fixture("ok.cp")), options: { mode: "safe" } });
    assert.equal(response.status, 200);
    assert.equal(response.json.status, "PASS");
    const artifact = response.json.artifact;
    assert.equal(artifact.kind, "executable");
    assert.equal(artifact.media_type, "application/octet-stream");
    assert.equal(artifact.target, "native_host");
    assert.match(artifact.artifact_id, /^[0-9a-f]{32}$/);
    assert.ok(Date.parse(artifact.expires_at) > Date.parse(artifact.created_at));

    const download = await fetch(`${server.base}/v1/artifacts/${artifact.artifact_id}`);
    assert.equal(download.status, 200);
    assert.equal(download.headers.get("x-artifact-sha256"), artifact.sha256);
    assert.equal(download.headers.get("content-type"), "application/octet-stream");
    assert.match(download.headers.get("content-disposition"), /^attachment; filename="executable-[0-9a-f]{8}"$/);
    assert.match(download.headers.get("cache-control"), /private, no-store/);
    const bytes = Buffer.from(await download.arrayBuffer());
    assert.equal(bytes.length, artifact.size_bytes);
    assert.equal(sha256(bytes), artifact.sha256);
    const header = bytes.subarray(0, 4).toString("hex");
    const expectedHeader = process.platform === "darwin" ? "cffaedfe" : "7f454c46";
    assert.equal(header, expectedHeader, `expected a Mach-O header on darwin or an ELF header elsewhere, got ${header}`);
  });

  test("object: -c emission is an object file, not an executable", async () => {
    const response = await postJson(server.base, "/v1/compile", {
      ...unit(fixture("ok.cp")),
      options: { mode: "safe" },
      emit: "object",
    });
    assert.equal(response.json.status, "PASS");
    assert.equal(response.json.artifact.kind, "object");
    assert.equal(response.json.artifact.inline_text, null);
    const download = await fetch(`${server.base}/v1/artifacts/${response.json.artifact.artifact_id}`);
    const bytes = Buffer.from(await download.arrayBuffer());
    assert.equal(sha256(bytes), response.json.artifact.sha256);
  });

  test("assembly: -S emission is textual and returned inline as well as by id", async () => {
    const response = await postJson(server.base, "/v1/compile", {
      ...unit(fixture("ok.cp")),
      options: { mode: "safe" },
      emit: "assembly",
    });
    assert.equal(response.json.status, "PASS");
    assert.equal(response.json.artifact.kind, "assembly");
    assert.equal(response.json.artifact.media_type, "text/plain");
    assert.equal(response.json.artifact.truncated, false);
    assert.match(response.json.artifact.inline_text, /\.text|\.globl|_main/);

    const download = await fetch(`${server.base}/v1/artifacts/${response.json.artifact.artifact_id}`);
    const text = await download.text();
    assert.equal(download.headers.get("content-type"), "text/plain");
    assert.equal(text, response.json.artifact.inline_text);
  });

  test("lowered_c: the emitted C is returned with its #line framing", async () => {
    const response = await postJson(server.base, "/v1/compile", {
      ...unit(fixture("ok.cp")),
      options: { mode: "safe" },
      emit: "lowered_c",
    });
    assert.equal(response.json.status, "PASS");
    assert.equal(response.json.artifact.kind, "lowered_c");
    assert.equal(response.json.artifact.media_type, "text/x-c");
    assert.match(response.json.artifact.inline_text, /#line 1 "main\.cp"/);
    assert.match(response.json.artifact.inline_text, /hello from c\+/);
  });

  test("an unknown or malformed artifact id is 404, never a 500", async () => {
    const unknown = await getJson(server.base, "/v1/artifacts/0123456789abcdef0123456789abcdef");
    assert.equal(unknown.status, 404);
    assert.equal(unknown.json.type, "urn:cplus:problem:artifact-not-found");

    const malformed = await getJson(server.base, "/v1/artifacts/not-an-id");
    assert.equal(malformed.status, 404);
    assert.equal(malformed.json.type, "urn:cplus:problem:not-found");
  });

  test("an artifact stops being served after its TTL", async () => {
    const response = await postJson(shortTtl.base, "/v1/compile", { ...unit(fixture("ok.cp")), options: { mode: "safe" } });
    const id = response.json.artifact.artifact_id;
    const fresh = await fetch(`${shortTtl.base}/v1/artifacts/${id}`);
    assert.equal(fresh.status, 200);
    await sleep(1100);
    const expired = await getJson(shortTtl.base, `/v1/artifacts/${id}`);
    // The sweeper runs on the same interval as the TTL, so an expired id is
    // either still tracked (410) or already reclaimed (404). Both are the
    // contract's own answers and neither may return bytes.
    assert.ok([404, 410].includes(expired.status), `unexpected status ${expired.status}`);
    assert.equal(
      expired.json.type,
      expired.status === 410 ? "urn:cplus:problem:artifact-expired" : "urn:cplus:problem:artifact-not-found",
    );
    assert.equal(expired.json.status, expired.status);
  });

  test("two simultaneous compiles keep their artifacts apart", async () => {
    const [pass, fail] = await Promise.all([
      postJson(server.base, "/v1/compile", { ...unit(fixture("ok.cp")), options: { mode: "safe" } }),
      postJson(server.base, "/v1/compile", { ...unit(fixture("bounds.cp")), options: { mode: "safe" } }),
    ]);
    assert.equal(pass.json.status, "PASS");
    assert.equal(fail.json.status, "FAIL");
    assert.equal(fail.json.artifact, null);

    const bytes = Buffer.from(await (await fetch(`${server.base}/v1/artifacts/${pass.json.artifact.artifact_id}`)).arrayBuffer());
    assert.equal(sha256(bytes), pass.json.artifact.sha256);

    const again = await postJson(server.base, "/v1/compile", { ...unit(fixture("ok.cp")), options: { mode: "safe" } });
    assert.notEqual(again.json.artifact.artifact_id, pass.json.artifact.artifact_id, "artifact ids must be unguessable, not derived");
    const againBytes = Buffer.from(await (await fetch(`${server.base}/v1/artifacts/${again.json.artifact.artifact_id}`)).arrayBuffer());
    assert.equal(sha256(againBytes), again.json.artifact.sha256, "each artifact must hash to its own descriptor");
  });

  test("a compiled artifact is byte-identical across downloads", async () => {
    const response = await postJson(server.base, "/v1/compile", { ...unit(fixture("ok.cp")), options: { mode: "safe" } });
    assert.equal(response.json.status, "PASS");
    const id = response.json.artifact.artifact_id;
    const first = Buffer.from(await (await fetch(`${server.base}/v1/artifacts/${id}`)).arrayBuffer());
    const second = Buffer.from(await (await fetch(`${server.base}/v1/artifacts/${id}`)).arrayBuffer());
    assert.equal(sha256(first), sha256(second));
    assert.equal(sha256(first), response.json.artifact.sha256);
  });
});

describe("e2e: /v1/run executes submitted programs", { skip: HAVE_TOOLCHAIN ? false : `no toolchain at ${TOOLCHAIN}` }, () => {
  let server;

  before(async () => {
    server = await startServer();
  });

  after(async () => {
    await server.stop();
  });

  test("valid program reads stdin, exits 0, and its stdout is returned verbatim", async () => {
    const response = await postJson(server.base, "/v1/run", {
      ...unit(fixture("sum.cp")),
      options: { mode: "safe" },
      stdin: "20 22\n",
    });
    assert.equal(response.status, 200);
    assert.equal(response.json.compile.status, "PASS");
    const execution = response.json.execution;
    assert.equal(execution.status, "EXITED");
    assert.equal(execution.exit_code, 0);
    assert.equal(execution.signal, null);
    assert.equal(execution.stdout, "42\n");
    assert.equal(execution.stderr, "");
    assert.equal(execution.stdout_truncated, false);
    assert.ok(["linux_userns_mountns_netns_seccomp_rlimits", "process_group_rlimits"].includes(execution.isolation));
    assert.equal(execution.sandbox.ambient_env, "none");
    assert.equal(execution.sandbox.process_group, "isolated");
    assert.ok(execution.wall_time_ms >= 0);
    assert.ok(response.json.timing.execution_ms >= 0);
  });

  test("valid program without stdin runs and prints exactly what it printed", async () => {
    const response = await postJson(server.base, "/v1/run", { ...unit(fixture("ok.cp")), options: { mode: "safe" } });
    assert.equal(response.json.execution.status, "EXITED");
    assert.equal(response.json.execution.exit_code, 0);
    assert.equal(response.json.execution.stdout, "hello from c+\n");
  });

  test("invalid program is a compile FAIL with NOT_RUN and no execution timing at all", async () => {
    const response = await postJson(server.base, "/v1/run", { ...unit(fixture("syntax.c")), options: { mode: "safe" } });
    assert.equal(response.status, 200);
    assert.equal(response.json.compile.status, "FAIL");
    assert.equal(response.json.execution.status, "NOT_RUN");
    assert.equal(response.json.execution.reason, "compile_failed");
    assert.equal(response.json.execution.exit_code, null);
    assert.equal(response.json.execution.stdout, "");
    assert.equal(response.json.timing.execution_ms, null);
  });

  test("a non-zero exit is EXITED with the exact code, and stdout is still captured", async () => {
    const response = await postJson(server.base, "/v1/run", { ...unit(fixture("exit7.cp")), options: { mode: "safe" } });
    assert.equal(response.json.execution.status, "EXITED");
    assert.equal(response.json.execution.exit_code, 7);
    assert.equal(response.json.execution.stdout, "bye\n");
  });

  test("a crash is SIGNALED with the signal named, never mistaken for an exit code", async () => {
    const response = await postJson(server.base, "/v1/run", { ...unit(fixture("abort.cp")), options: { mode: "safe" } });
    assert.equal(response.json.execution.status, "SIGNALED");
    assert.equal(response.json.execution.signal, "SIGABRT");
    assert.equal(response.json.execution.exit_code, null);
  });

  test("an infinite loop is TIMEOUT, the group is killed, and the next request still works", async () => {
    const response = await postJson(server.base, "/v1/run", {
      ...unit(fixture("spin_check.cp")),
      options: { mode: "safe" },
      limits: { wall_time_ms: 2000 },
    });
    assert.equal(response.json.execution.status, "TIMEOUT");
    assert.ok(response.json.execution.timed_out_at_ms > 0);
    assert.equal(response.json.execution.exit_code, null);

    const next = await postJson(server.base, "/v1/run", { ...unit(fixture("ok.cp")), options: { mode: "safe" } });
    assert.equal(next.json.execution.status, "EXITED");
    assert.equal(next.json.execution.exit_code, 0);
  });

  test("a program that ignores SIGTERM is escalated to SIGKILL and still ends as TIMEOUT", async () => {
    const started = Date.now();
    const response = await postJson(server.base, "/v1/run", {
      ...unit(fixture("stubborn.cp")),
      options: { mode: "legacy_c" },
      limits: { wall_time_ms: 2000 },
    });
    const elapsed = Date.now() - started;
    assert.equal(response.json.execution.status, "TIMEOUT");
    assert.ok(elapsed < 6000, `the group was not killed promptly: ${elapsed}ms`);

    const next = await postJson(server.base, "/v1/run", { ...unit(fixture("ok.cp")), options: { mode: "safe" } });
    assert.equal(next.json.execution.status, "EXITED");
  });

  test("output produced after the cap is dropped, not buffered", async () => {
    const response = await postJson(server.base, "/v1/run", {
      ...unit(fixture("trickle.cp")),
      options: { mode: "legacy_c" },
      limits: { wall_time_ms: 5000, output_bytes: 1024 },
    });
    const execution = response.json.execution;
    assert.equal(execution.status, "RESOURCE_EXCEEDED");
    assert.equal(execution.limit_kind, "output_bytes");
    assert.equal(execution.stdout_truncated, true);
    assert.ok(Buffer.byteLength(execution.stdout) <= 1024);
  });

  test("an output flood is RESOURCE_EXCEEDED with truncation flags and bounded bytes", async () => {
    const response = await postJson(server.base, "/v1/run", {
      ...unit(fixture("flood.cp")),
      options: { mode: "safe" },
      limits: { wall_time_ms: 4000, output_bytes: 1024 },
    });
    const execution = response.json.execution;
    assert.equal(execution.status, "RESOURCE_EXCEEDED");
    assert.equal(execution.limit_kind, "output_bytes");
    assert.equal(execution.stdout_truncated, true);
    assert.ok(Buffer.byteLength(execution.stdout) <= 1024, `stdout was ${Buffer.byteLength(execution.stdout)} bytes`);
  });

  test("a CPU budget is enforced by the kernel and reported as cpu_time", async (t) => {
    const response = await postJson(server.base, "/v1/run", {
      ...unit(fixture("burn.cp")),
      options: { mode: "safe" },
      limits: { cpu_time_ms: 1000, wall_time_ms: 10_000 },
    });
    const execution = response.json.execution;
    t.diagnostic("RLIMIT_CPU has one-second granularity, so the wall budget is ten times the CPU budget here.");
    assert.equal(execution.status, "RESOURCE_EXCEEDED");
    assert.equal(execution.limit_kind, "cpu_time");
    // The sandbox sets a distinct soft/hard RLIMIT_CPU and delivers SIGXCPU;
    // the unsandboxed shell `ulimit -t` path can reach the hard limit and die
    // with SIGKILL on linux. Both are the kernel enforcing the limit, and the
    // verdict above is what the contract promises.
    const expectedSignals = process.platform === "linux" ? ["SIGXCPU", "SIGKILL"] : ["SIGXCPU"];
    assert.ok(
      expectedSignals.includes(execution.signal),
      `expected a kernel RLIMIT_CPU signal (${expectedSignals.join("|")}) on ${process.platform}, got ${execution.signal}`,
    );
  });

  test("args reach argv intact, including spaces and shell metacharacters", async () => {
    const argv = ["two words", "a;b$(whoami)", "q'uote"];
    // Safe mode with the warning opt-out, not `legacy_c`: the only diagnostic
    // is the unverifiable `argv` extent warning, which must not force a caller
    // out of the memory-safe mode.
    const response = await postJson(server.base, "/v1/run", {
      ...unit(fixture("argv.cp")),
      options: { mode: "safe", warnings_as_errors: false },
      args: argv,
    });
    assert.equal(response.json.compile.status, "PASS");
    assert.equal(response.json.compile.safety.legacy_c, false);
    assert.equal(response.json.execution.status, "EXITED");
    assert.equal(response.json.execution.stdout, "[two words][a;b$(whoami)][q'uote]|4\n");
  });

  test("two concurrent runs with different stdin do not cross-contaminate", async () => {
    const [left, right] = await Promise.all([
      postJson(server.base, "/v1/run", { ...unit(fixture("sum.cp")), options: { mode: "safe" }, stdin: "1 2\n" }),
      postJson(server.base, "/v1/run", { ...unit(fixture("sum.cp")), options: { mode: "safe" }, stdin: "30 12\n" }),
    ]);
    assert.equal(left.json.execution.stdout, "3\n");
    assert.equal(right.json.execution.stdout, "42\n");
  });

  test("filesystem isolation is enforced where available and never overstated where it is not", async (t) => {
    const version = await getJson(server.base, "/v1/version");
    const response = await postJson(server.base, "/v1/run", {
      ...unit(fixture("touch.cp")),
      options: { mode: "legacy_c" },
      args: ["/etc/hosts"],
    });
    const execution = response.json.execution;
    if (version.json.capabilities.execution.native === "sandboxed") {
      assert.equal(execution.sandbox.filesystem, "private_workspace");
      assert.equal(execution.sandbox.network, "denied");
      assert.match(execution.stdout, /read=0\nwrite=1\n/);
      return;
    }
    assert.match(execution.stdout, /read=1\nwrite=1\n/);
    assert.equal(execution.sandbox.filesystem, "not_isolated");
    assert.equal(version.json.capabilities.execution.isolation, "process_group_rlimits");
    t.diagnostic("UNSUPPORTED: this build denies neither filesystem nor network; the response says so explicitly.");
    t.skip("no filesystem isolation to assert: the program read a file outside its temp dir");
  });
});

describe("e2e: run when execution is disabled", { skip: HAVE_TOOLCHAIN ? false : `no toolchain at ${TOOLCHAIN}` }, () => {
  let server;

  before(async () => {
    mkdirSync(OUT, { recursive: true });
    server = await startServer({ env: { CPLUS_API_EXECUTION: "disabled" } });
  });

  after(async () => {
    await server.stop();
  });

  test("NOT_RUN is reported honestly and a marker-writing program never runs", async () => {
    const marker = path.join(OUT, `marker-${process.pid}-disabled.txt`);
    const response = await postJson(server.base, "/v1/run", {
      ...unit(fixture("marker.c").replaceAll("@MARKER@", marker)),
      options: { mode: "safe" },
    });
    assert.equal(response.status, 200);
    assert.equal(response.json.compile.status, "PASS");
    assert.equal(response.json.execution.status, "NOT_RUN");
    assert.equal(response.json.execution.reason, "native_execution_disabled");
    assert.equal(response.json.execution.isolation, "none_compile_only");
    assert.equal(response.json.execution.wall_time_ms, 0);
    await sleep(50);
    assert.equal(existsSync(marker), false, "the submitted program must never have run");

    const version = await getJson(server.base, "/v1/version");
    assert.equal(version.json.capabilities.execution.native, "disabled");
    assert.deepEqual(version.json.capabilities.execution.runnable_targets, []);
  });
});

function writeStubToolchain() {
  mkdirSync(OUT, { recursive: true });
  const log = path.join(OUT, `stub-${process.pid}.argv`);
  const scriptPath = path.join(OUT, `stub-${process.pid}.sh`);
  const script = `#!/bin/sh
LOG='${log}'
case "$1" in
  --version) printf 'C+ 9.9.9-stub\\nLanguage: stub\\n'; exit 0 ;;
  --print-sanitizers) printf 'supported sanitizers: undefined, integer\\n'; exit 0 ;;
esac
cmd="$1"
file="$2"
shift 2
out=''
lowered=''
prev=''
for a in "$@"; do
  if [ "$prev" = '-o' ]; then out="$a"; fi
  if [ "$prev" = '--emit-c' ]; then lowered="$a"; fi
  prev="$a"
done
{
  printf 'cmd=%s\\n' "$cmd"
  printf 'file=%s\\n' "$file"
  for a in "$@"; do printf 'arg=%s\\n' "$a"; done
} > "$LOG"
case "$file" in
  slow.cp) sleep 3; ;;
  noverdict.cp) exit 0 ;;
  unclassified.cp) printf 'noise on stderr\\n' >&2; exit 3 ;;
  refused.cp) printf 'error: option --frobnicate is not recognised\\n' >&2; exit 1 ;;
  iofail.cp) printf 'error: cannot write temporary file\\n' >&2; exit 1 ;;
  noart.cp) exit 0 ;;
  conflict.cp) printf 'error: unsupported sanitizer combination: thread with legacy_c\\n' >&2; exit 1 ;;
  chatty.cp) i=0; while [ $i -lt 300 ]; do printf 'noise line %s from the stub backend\\n' "$i" >&2; i=$((i+1)); done; exit 1 ;;
esac
if [ -n "$lowered" ]; then printf '/* stub lowered */\\n' > "$lowered"; fi
if [ "$cmd" = 'check' ]; then printf 'check: %s ok\\n' "$file"; exit 0; fi
if [ -n "$out" ]; then printf 'stub artifact\\n' > "$out"; fi
exit 0
`;
  writeFileSync(scriptPath, script, { mode: 0o755 });
  return {
    path: scriptPath,
    read: () => {
      const lines = readFileSync(log, "utf8").split("\n").filter(Boolean);
      return {
        cmd: lines.find((line) => line.startsWith("cmd="))?.slice(4),
        file: lines.find((line) => line.startsWith("file="))?.slice(5),
        args: lines.filter((line) => line.startsWith("arg=")).map((line) => line.slice(4)),
      };
    },
  };
}

describe("e2e: every option field reaches the toolchain", { skip: HAVE_TOOLCHAIN ? false : `no toolchain at ${TOOLCHAIN}` }, () => {
  let server;
  let stub;

  before(async () => {
    stub = writeStubToolchain();
    server = await startServer({ toolchain: stub.path });
  });

  after(async () => {
    await server.stop();
  });

  const flags = (args) => args.filter((argument) => !argument.startsWith("/"));

  test("safe, strict, release, auto-runtime, sanitizers and defines all appear as flags", async () => {
    const response = await postJson(server.base, "/v1/compile", {
      ...unit("int main(void) { return 0; }\n"),
      options: {
        mode: "safe",
        opt: "release",
        strict: true,
        auto_runtime: true,
        sanitizers: ["undefined", "integer"],
        defines: ["FEATURE", "LEVEL=3"],
      },
    });
    assert.equal(response.json.status, "PASS");
    const recorded = stub.read();
    assert.equal(recorded.cmd, "build");
    assert.equal(recorded.file, "main.cp");
    assert.deepEqual(flags(recorded.args), [
      "--release",
      "--strict",
      "--auto-runtime",
      "--sanitize=undefined,integer",
      "-DFEATURE",
      "-DLEVEL=3",
      "-o",
    ]);
  });

  test("legacy_c, debug and empty lists add no flags that were not asked for", async () => {
    await postJson(server.base, "/v1/compile", {
      ...unit("int main(void) { return 0; }\n"),
      options: { mode: "legacy_c", opt: "debug", sanitizers: [], defines: [] },
    });
    const recorded = stub.read();
    assert.deepEqual(flags(recorded.args), ["--legacy-c", "-o"]);
  });

  test("each emit kind maps to its own toolchain invocation", async () => {
    await postJson(server.base, "/v1/compile", { ...unit("int main(void) { return 0; }\n"), options: { mode: "safe" }, emit: "object" });
    assert.deepEqual(flags(stub.read().args), ["-c", "-o"]);

    await postJson(server.base, "/v1/compile", { ...unit("int main(void) { return 0; }\n"), options: { mode: "safe" }, emit: "assembly" });
    assert.deepEqual(flags(stub.read().args), ["-S", "-o"]);

    const lowered = await postJson(server.base, "/v1/compile", {
      ...unit("int main(void) { return 0; }\n"),
      options: { mode: "safe" },
      emit: "lowered_c",
    });
    assert.equal(lowered.json.status, "PASS");
    assert.equal(stub.read().cmd, "check");
    assert.ok(stub.read().args.includes("--emit-c"));
  });

  test("check never asks the toolchain to link", async () => {
    await postJson(server.base, "/v1/check", { ...unit("int main(void) { return 0; }\n"), options: { mode: "safe" } });
    const recorded = stub.read();
    assert.equal(recorded.cmd, "check");
    assert.deepEqual(flags(recorded.args), []);
  });

  test("the documented rejection of strict with legacy_c is a 422, not a silent no-op", async () => {
    const response = await postJson(server.base, "/v1/check", {
      ...unit("int main(void) { return 0; }\n"),
      options: { mode: "legacy_c", strict: true },
    });
    assert.equal(response.status, 422);
    assert.ok(response.json.errors.some((error) => error.location === "/options/strict"));
  });

  test("warnings_as_errors: false is the only value that adds a warning flag", async () => {
    const relaxed = await postJson(server.base, "/v1/check", {
      ...unit("int main(void) { return 0; }\n"),
      options: { mode: "safe", warnings_as_errors: false },
    });
    assert.equal(relaxed.status, 200);
    assert.deepEqual(flags(stub.read().args), ["--no-werror"]);

    const fatal = await postJson(server.base, "/v1/check", {
      ...unit("int main(void) { return 0; }\n"),
      options: { mode: "safe", warnings_as_errors: true },
    });
    assert.equal(fatal.status, 200);
    assert.deepEqual(flags(stub.read().args), [], "warnings are already fatal, so no -Werror is needed");
  });

  test("the documented rejection of strict with warnings_as_errors: false is a 422, not a silent no-op", async () => {
    const response = await postJson(server.base, "/v1/check", {
      ...unit("int main(void) { return 0; }\n"),
      options: { mode: "safe", strict: true, warnings_as_errors: false },
    });
    assert.equal(response.status, 422);
    assert.equal(response.json.type, "urn:cplus:problem:unprocessable-request");
    assert.ok(response.json.errors.some((error) => error.location === "/options/warnings_as_errors"));
  });
});

describe("e2e: options change what the real compiler does", { skip: HAVE_TOOLCHAIN ? false : `no toolchain at ${TOOLCHAIN}` }, () => {
  let server;
  const advertised = [];

  before(async () => {
    mkdirSync(path.join(OUT, "probe"), { recursive: true });
    writeFileSync(path.join(OUT, "probe", "ok.cp"), fixture("ok.cp"));
    server = await startServer();
    const version = await getJson(server.base, "/v1/version");
    advertised.push(...version.json.capabilities.sanitizers);
  });

  after(async () => {
    await server.stop();
  });

  test("strict: a shape DEFAULT accepts is rejected by STRICT with a located diagnostic", async () => {
    const relaxed = await postJson(server.base, "/v1/check", { ...unit(fixture("strict_flip.cp")), options: { mode: "safe" } });
    const strict = await postJson(server.base, "/v1/check", {
      ...unit(fixture("strict_flip.cp")),
      options: { mode: "safe", strict: true },
    });
    assert.equal(relaxed.json.status, "PASS");
    assert.equal(strict.json.status, "FAIL");
    const errors = strict.json.diagnostics.filter((diagnostic) => diagnostic.severity === "error");
    assert.ok(errors.length > 0);
    assert.ok(errors.some((diagnostic) => diagnostic.line !== null));
  });

  test("warnings_as_errors: false compiles a program that only warns, and the default still rejects it", async () => {
    const relaxed = await postJson(server.base, "/v1/compile", {
      ...unit(fixture("argv.cp")),
      options: { mode: "safe", warnings_as_errors: false },
    });
    assert.equal(relaxed.status, 200);
    assert.equal(relaxed.json.status, "PASS");
    assert.ok(relaxed.json.artifact, "a program that only warns must still produce an artifact");
    assert.equal(relaxed.json.safety.legacy_c, false, "this must not need the memory-unsafe mode");
    assert.equal(relaxed.json.safety.warnings_as_errors, false);
    // The warning is reported, not silenced: nothing here proves the subscript
    // is in bounds, so the PASS carries no safety claim.
    assert.ok(
      relaxed.json.diagnostics.some((diagnostic) => diagnostic.severity === "warning" && diagnostic.code === "CPLUS-FFI"),
      `the downgraded warning must still be reported, saw ${JSON.stringify(relaxed.json.diagnostics)}`,
    );

    const byDefault = await postJson(server.base, "/v1/compile", { ...unit(fixture("argv.cp")), options: { mode: "safe" } });
    assert.equal(byDefault.status, 200);
    assert.equal(byDefault.json.status, "FAIL");
    assert.equal(byDefault.json.artifact, null);
    assert.equal(byDefault.json.safety.warnings_as_errors, true);
  });

  test("defines: a build-time gate flips from FAIL to PASS when the define is sent", async () => {
    const without = await postJson(server.base, "/v1/check", { ...unit(fixture("gate.cp")), options: { mode: "safe" } });
    assert.equal(without.json.status, "FAIL");
    const withDefine = await postJson(server.base, "/v1/check", {
      ...unit(fixture("gate.cp")),
      options: { mode: "safe", defines: ["ENABLE_GREETING"] },
    });
    assert.equal(withDefine.json.status, "PASS");
  });

  test("opt: release produces a different, smaller binary than debug", async () => {
    const debug = await postJson(server.base, "/v1/compile", { ...unit(fixture("ok.cp")), options: { mode: "safe", opt: "debug" } });
    const release = await postJson(server.base, "/v1/compile", { ...unit(fixture("ok.cp")), options: { mode: "safe", opt: "release" } });
    assert.equal(debug.json.status, "PASS");
    assert.equal(release.json.status, "PASS");
    assert.notEqual(debug.json.artifact.sha256, release.json.artifact.sha256);
    assert.ok(
      release.json.artifact.size_bytes < debug.json.artifact.size_bytes,
      `release ${release.json.artifact.size_bytes} vs debug ${debug.json.artifact.size_bytes}`,
    );
  });

  test("sanitizers: every advertised name matches the toolchain's own probe verdict", async () => {
    assert.ok(advertised.length > 0);
    for (const sanitizer of advertised) {
      const probe = spawnSync(TOOLCHAIN, ["build", "ok.cp", `--sanitize=${sanitizer}`, "-o", "probe.out"], {
        cwd: path.join(OUT, "probe"),
        encoding: "utf8",
      });
      const response = await postJson(server.base, "/v1/compile", {
        ...unit(fixture("ok.cp")),
        options: { mode: "safe", sanitizers: [sanitizer] },
      });
      assert.equal(response.status, 200);
      if (probe.status === 0) {
        assert.equal(response.json.status, "PASS", `${sanitizer} probe passed but API said ${response.json.status}`);
        assert.equal(response.json.safety.sanitizer_probe_executed, true);
      } else {
        assert.equal(response.json.status, "UNSUPPORTED", `${sanitizer} probe failed but API said ${response.json.status}`);
        assert.equal(response.json.reason, "sanitizer_unavailable_on_host");
      }
    }

    const empty = await postJson(server.base, "/v1/compile", { ...unit(fixture("ok.cp")), options: { mode: "safe", sanitizers: [] } });
    assert.equal(empty.json.status, "PASS");
    assert.equal(empty.json.safety.sanitizer_probe_executed, false);
  });

  test("auto_runtime: the flag reaches the toolchain, and today's link outcome is coherent", async () => {
    const response = await postJson(server.base, "/v1/compile", {
      ...unit(fixture("ok.cp")),
      options: { mode: "safe", auto_runtime: true },
    });
    assert.equal(response.status, 200);
    assert.notEqual(response.json.status, "UNSUPPORTED");
    if (response.json.status === "FAIL") {
      const symbols = response.json.diagnostics.filter((diagnostic) =>
        /cplus_set_auto_runtime/.test(`${diagnostic.message} ${diagnostic.notes.map((note) => note.message).join(" ")}`),
      );
      assert.ok(symbols.length > 0, `auto_runtime FAIL must name the missing runtime symbol, saw ${JSON.stringify(response.json.diagnostics)}`);
    } else {
      assert.equal(response.json.status, "PASS");
    }
  });
});

describe("e2e: both library surfaces work over the API", { skip: HAVE_TOOLCHAIN ? false : `no toolchain at ${TOOLCHAIN}` }, () => {
  let server;

  before(async () => {
    server = await startServer();
  });

  after(async () => {
    await server.stop();
  });

  test("modern C+ (stdlib/ctl vector) compiles and runs", async () => {
    const budget = { wall_time_ms: 10_000 };
    const compiled = await postJson(server.base, "/v1/compile", {
      ...unit(fixture("ctl_vector.cp")),
      options: { mode: "safe" },
      limits: budget,
    });
    assert.equal(compiled.json.status, "PASS");
    assert.equal(compiled.json.artifact.kind, "executable");

    const executed = await postJson(server.base, "/v1/run", {
      ...unit(fixture("ctl_vector.cp")),
      options: { mode: "safe" },
      limits: budget,
    });
    assert.equal(executed.json.compile.status, "PASS");
    assert.equal(executed.json.execution.status, "EXITED");
    assert.equal(executed.json.execution.stdout, "42\n");
  });

  test("plain C compiles and runs", async () => {
    const compiled = await postJson(server.base, "/v1/compile", { ...unit(fixture("ok.cp")), options: { mode: "legacy_c" } });
    assert.equal(compiled.json.status, "PASS");
    const executed = await postJson(server.base, "/v1/run", { ...unit(fixture("ok.cp")), options: { mode: "legacy_c" } });
    assert.equal(executed.json.execution.status, "EXITED");
    assert.equal(executed.json.execution.stdout, "hello from c+\n");
  });
});

describe("e2e: transport errors are never verdicts", { skip: HAVE_TOOLCHAIN ? false : `no toolchain at ${TOOLCHAIN}` }, () => {
  let server;

  before(async () => {
    server = await startServer();
  });

  after(async () => {
    await server.stop();
  });

  test("400 for a body that is not JSON", async () => {
    const response = await call(server.base, "POST", "/v1/check", { body: "{" });
    assert.equal(response.status, 400);
    assert.equal(response.json.type, "urn:cplus:problem:invalid-json");
  });

  test("415 for a body that is not declared as JSON", async () => {
    const response = await call(server.base, "POST", "/v1/check", {
      headers: { "content-type": "text/plain" },
      body: JSON.stringify({ ...unit("int main(void){return 0;}\n"), options: { mode: "safe" } }),
    });
    assert.equal(response.status, 415);
    assert.equal(response.json.type, "urn:cplus:problem:unsupported-media-type");
  });

  test("413 for a body past the transport cap", async () => {
    const response = await call(server.base, "POST", "/v1/check", {
      body: JSON.stringify({ ...unit("x".repeat(2 * 1024 * 1024)), options: { mode: "safe" } }),
    });
    assert.equal(response.status, 413);
    assert.equal(response.json.type, "urn:cplus:problem:payload-too-large");
  });

  test("413 for source that is merely one byte over the documented limit", async () => {
    const source = "x".repeat(1024 * 1024 + 1);
    const response = await postJson(server.base, "/v1/check", {
      source: { content: source, filename: "big.cp" },
      options: { mode: "safe" },
    });
    assert.equal(response.status, 413);
    assert.equal(response.json.type, "urn:cplus:problem:payload-too-large");
    assert.ok(response.json.errors.some((error) => error.location === "/source/content"));
  });

  test("413 for stdin past the documented limit on run", async () => {
    const response = await postJson(server.base, "/v1/run", {
      ...unit(fixture("sum.cp")),
      options: { mode: "safe" },
      stdin: "x".repeat(64 * 1024 + 1),
    });
    assert.equal(response.status, 413);
    assert.ok(response.json.errors.some((error) => error.location === "/stdin"));
  });

  test("422 names every offending field and stays distinct from 413", async () => {
    const cases = [
      ["/v1/check", { ...unit("int main(void){return 0;}\n"), options: { mode: "safe" }, flags: ["-O3"] }, "/flags"],
      ["/v1/check", { source: { content: "int main(void){return 0;}\n", filename: "../escape.cp" }, options: { mode: "safe" } }, "/source/filename"],
      ["/v1/check", { source: { content: "int main(void){return 0;}\n" }, options: { mode: "turbo" } }, "/options/mode"],
      ["/v1/check", { source: { content: "int main(void){return 0;}\n" }, options: { mode: "safe", opt: "fast" } }, "/options/opt"],
      ["/v1/check", { source: { content: "int main(void){return 0;}\n" }, options: { mode: "safe", strict: "yes" } }, "/options/strict"],
      ["/v1/check", { source: { content: "int main(void){return 0;}\n" }, options: { mode: "safe", sanitizers: "address" } }, "/options/sanitizers"],
      ["/v1/check", { source: { content: "int main(void){return 0;}\n" }, options: { mode: "safe", sanitizers: ["address", "address"] } }, "/options/sanitizers"],
      ["/v1/check", { source: { content: "int main(void){return 0;}\n" }, options: { mode: "safe", sanitizers: ["nope"] } }, "/options/sanitizers/0"],
      ["/v1/check", { source: { content: "int main(void){return 0;}\n" }, options: { mode: "safe", defines: ["-include evil.h"] } }, "/options/defines/0"],
      ["/v1/check", { source: { content: "int main(void){return 0;}\n" }, options: { mode: "safe", defines: "FEATURE" } }, "/options/defines"],
      ["/v1/check", { source: { content: "int main(void){return 0;}\n" }, options: { mode: "safe", defines: Array.from({ length: 65 }, (_, i) => `D${i}`) } }, "/options/defines"],
      ["/v1/check", { source: { content: "int main(void){return 0;}\n" }, options: { mode: "safe", sanitizers: ["address", "undefined", "memory", "thread", "leak"] } }, "/options/sanitizers"],
      ["/v1/check", { source: { content: "int main(void){return 0;}\n" }, options: { mode: "safe", auto_runtime: "yes" } }, "/options/auto_runtime"],
      ["/v1/check", { source: { content: "int main(void){return 0;}\n" }, options: { mode: "safe", surprise: true } }, "/options/surprise"],
      ["/v1/check", { source: { content: "int main(void){return 0;}\n" }, options: { mode: "safe" }, limits: { wall_time_ms: 5 } }, "/limits/wall_time_ms"],
      ["/v1/check", { source: { content: "int main(void){return 0;}\n" }, options: { mode: "safe" }, limits: { cpu_time_ms: "fast" } }, "/limits/cpu_time_ms"],
      ["/v1/check", { source: { content: "int main(void){return 0;}\n" }, options: { mode: "safe" }, limits: { nope: 1 } }, "/limits/nope"],
      ["/v1/check", { source: { content: "int main(void){return 0;}\n" }, options: { mode: "safe" }, limits: 7 }, "/limits"],
      ["/v1/check", { source: { content: "int main(void){return 0;}\n" }, options: { mode: "safe" }, target: "mips" }, "/target"],
      ["/v1/check", { source: { content: "int main(void){return 0;}\n" }, options: { mode: "safe" }, emit: "executable" }, "/emit"],
      ["/v1/check", { ...unit("int main(void){return 0;}\n"), options: { mode: "safe" }, stdin: "ignored" }, "/stdin"],
      ["/v1/check", { source: { content: 42 }, options: { mode: "safe" } }, "/source/content"],
      ["/v1/check", { options: { mode: "safe" } }, "/source"],
      ["/v1/check", { source: { content: "int main(void){return 0;}\n" }, options: null }, "/options"],
      ["/v1/compile", { source: { content: "int main(void){return 0;}\n" }, options: { mode: "safe" }, emit: "preprocessed" }, "/emit"],
      ["/v1/run", { ...unit("int main(void){return 0;}\n"), options: { mode: "safe" }, args: ["ok", 7] }, "/args/1"],
      ["/v1/run", { ...unit("int main(void){return 0;}\n"), options: { mode: "safe" }, args: new Array(17).fill("a") }, "/args"],
      ["/v1/run", { ...unit("int main(void){return 0;}\n"), options: { mode: "safe" }, args: "nope" }, "/args"],
      ["/v1/run", { ...unit("int main(void){return 0;}\n"), options: { mode: "safe" }, stdin: 5 }, "/stdin"],
      ["/v1/check", [], "/"],
    ];
    for (const [endpoint, body, expected] of cases) {
      const response = await postJson(server.base, endpoint, body);
      assert.equal(response.status, 422, `${endpoint} ${expected}: ${response.text}`);
      assert.equal(response.json.type, "urn:cplus:problem:unprocessable-request");
      assert.ok(
        response.json.errors.some((error) => error.location === expected),
        `${endpoint} ${expected} missing from ${JSON.stringify(response.json.errors)}`,
      );
    }
  });

  test("404 and 405 are distinguishable", async () => {
    const unknown = await getJson(server.base, "/v1/nope");
    assert.equal(unknown.status, 404);
    assert.equal(unknown.json.type, "urn:cplus:problem:not-found");

    const wrongMethod = await getJson(server.base, "/v1/check");
    assert.equal(wrongMethod.status, 405);
    assert.equal(wrongMethod.json.type, "urn:cplus:problem:method-not-allowed");
  });

  test("a client disconnect stops a running worker well before its budget", async () => {
    const body = { ...unit(fixture("spin_check.cp")), options: { mode: "safe" }, limits: { wall_time_ms: 5000 } };
    const pending = postAndDisconnect(server.base, "/v1/run", body, 900);
    let busy = false;
    for (let attempt = 0; attempt < 60 && !busy; attempt += 1) {
      const health = await getJson(server.base, "/v1/health");
      busy = health.json.checks.find((check) => check.name === "compile_workers").detail.startsWith("1/2 busy");
      if (!busy) await sleep(25);
    }
    assert.ok(busy, "the request never occupied a worker, so the disconnect proves nothing");
    const started = Date.now();
    assert.equal(await pending, "disconnected");
    let detail = "1/2 busy";
    for (let attempt = 0; attempt < 200; attempt += 1) {
      const health = await getJson(server.base, "/v1/health");
      detail = health.json.checks.find((check) => check.name === "compile_workers").detail;
      if (detail.startsWith("0/2 busy")) break;
      await sleep(20);
    }
    assert.match(detail, /^0\/2 busy, 0 queued$/, "the worker was still running after the caller went away");
    assert.ok(Date.now() - started < 3500, "cancellation must beat the 5000 ms wall budget");
    const after = await postJson(server.base, "/v1/check", { ...unit(fixture("ok.cp")), options: { mode: "safe" } });
    assert.equal(after.json.status, "PASS");
  });
});

describe("e2e: authentication, back-pressure and worker failure", { skip: HAVE_TOOLCHAIN ? false : `no toolchain at ${TOOLCHAIN}` }, () => {
  let keyed;
  let single;
  let missing;
  let stubServer;
  let stub;

  before(async () => {
    keyed = await startServer({ env: { CPLUS_API_KEYS: "alpha,bravo" } });
    single = await startServer({ env: { CPLUS_API_MAX_JOBS: "1" } });
    missing = await startServer({ toolchain: path.join(OUT, "no-such-toolchain") });
    stub = writeStubToolchain();
    stubServer = await startServer({ toolchain: stub.path });
  });

  after(async () => {
    await keyed.stop();
    await single.stop();
    await missing.stop();
    await stubServer.stop();
  });

  test("401 without a bearer key, 200 with one, on every guarded route", async () => {
    const anonymous = await postJson(keyed.base, "/v1/check", { ...unit(fixture("ok.cp")), options: { mode: "safe" } });
    assert.equal(anonymous.status, 401);
    assert.equal(anonymous.json.type, "urn:cplus:problem:unauthenticated");

    const wrong = await postJson(keyed.base, "/v1/check", { ...unit(fixture("ok.cp")), options: { mode: "safe" } }, { authorization: "Bearer nope" });
    assert.equal(wrong.status, 401);

    const anonymousArtifact = await getJson(keyed.base, "/v1/artifacts/0123456789abcdef0123456789abcdef");
    assert.equal(anonymousArtifact.status, 401);

    const authorized = await postJson(
      keyed.base,
      "/v1/compile",
      { ...unit(fixture("ok.cp")), options: { mode: "safe" } },
      { authorization: "Bearer bravo" },
    );
    assert.equal(authorized.status, 200);
    assert.equal(authorized.json.status, "PASS");

    const download = await fetch(`${keyed.base}/v1/artifacts/${authorized.json.artifact.artifact_id}`, {
      headers: { authorization: "Bearer bravo" },
    });
    assert.equal(download.status, 200);
  });

  test("execution stays off for a keyed deployment unless the operator says otherwise", async () => {
    const response = await postJson(
      keyed.base,
      "/v1/run",
      { ...unit(fixture("ok.cp")), options: { mode: "safe" } },
      { authorization: "Bearer alpha" },
    );
    assert.equal(response.status, 200);
    assert.equal(response.json.execution.status, "NOT_RUN");
    assert.equal(response.json.execution.reason, "native_execution_disabled");
  });

  test("429 once the backlog exceeds four times the worker count", async () => {
    const body = { ...unit(fixture("spin_check.cp")), options: { mode: "safe" }, limits: { wall_time_ms: 2000 } };
    const responses = await Promise.all(Array.from({ length: 6 }, () => postJson(single.base, "/v1/check", body)));
    const statuses = responses.map((response) => response.status);
    assert.ok(statuses.includes(429), `expected a 429 among ${statuses}`);
    assert.ok(statuses.includes(200), `expected at least one accepted request among ${statuses}`);
    const limited = responses.find((response) => response.status === 429);
    assert.equal(limited.json.type, "urn:cplus:problem:rate-limited");
    assert.equal(limited.headers.get("retry-after"), "1");
  });

  test("a missing toolchain is 503 on verdicts and reported in health, never a 500", async () => {
    const version = await getJson(missing.base, "/v1/version");
    assert.equal(version.status, 503);
    assert.equal(version.json.type, "urn:cplus:problem:worker-unavailable");

    const health = await getJson(missing.base, "/v1/health");
    assert.equal(health.status, 200);
    assert.equal(health.json.status, "unavailable");
    assert.equal(health.json.checks.find((check) => check.name === "toolchain").status, "unavailable");

    const check = await postJson(missing.base, "/v1/check", { ...unit(fixture("ok.cp")), options: { mode: "safe" } });
    assert.equal(check.status, 503);
    assert.equal(check.json.type, "urn:cplus:problem:worker-unavailable");
  });

  test("a toolchain I/O failure is 500, not a FAIL verdict", async () => {
    const response = await postJson(stubServer.base, "/v1/check", { ...unit("int main(void){return 0;}\n", "iofail.cp"), options: { mode: "safe" } });
    assert.equal(response.status, 500);
    assert.equal(response.json.type, "urn:cplus:problem:internal-error");
  });

  test("success without an artifact is 500 rather than a broken download", async () => {
    const response = await postJson(stubServer.base, "/v1/compile", { ...unit("int main(void){return 0;}\n", "noart.cp"), options: { mode: "safe" } });
    assert.equal(response.status, 500);
    assert.match(response.json.detail, /produced no artifact/);
  });

  test("exit 0 without a verdict line is UNKNOWN, and an unclassifiable failure too", async () => {
    const noVerdict = await postJson(stubServer.base, "/v1/check", { ...unit("int main(void){return 0;}\n", "noverdict.cp"), options: { mode: "safe" } });
    assert.equal(noVerdict.json.status, "UNKNOWN");
    assert.equal(noVerdict.json.reason, "verdict_not_reported");
    assert.equal(noVerdict.json.safety.memory_safety_checked, false);

    const unclassified = await postJson(stubServer.base, "/v1/check", {
      ...unit("int main(void){return 0;}\n", "unclassified.cp"),
      options: { mode: "safe" },
    });
    assert.equal(unclassified.json.status, "UNKNOWN");
    assert.equal(unclassified.json.reason, "unclassified_failure");
  });

  test("a driver refusal is UNSUPPORTED with a driver reason, not FAIL", async () => {
    const response = await postJson(stubServer.base, "/v1/check", { ...unit("int main(void){return 0;}\n", "refused.cp"), options: { mode: "safe" } });
    assert.equal(response.json.status, "UNSUPPORTED");
    assert.equal(response.json.reason, "toolchain_refused_request");
  });

  test("sanitizer_probe_executed is only true when the request reached a probe", async () => {
    const routed = await postJson(stubServer.base, "/v1/compile", {
      ...unit("int main(void){return 0;}\n", "probe.cp"),
      options: { mode: "safe", sanitizers: ["undefined"] },
    });
    assert.equal(routed.json.status, "PASS");
    assert.equal(routed.json.safety.sanitizer_probe_executed, true);

    const timedOut = await postJson(stubServer.base, "/v1/compile", {
      ...unit("int main(void){return 0;}\n", "slow.cp"),
      options: { mode: "safe", sanitizers: ["undefined"] },
      limits: { wall_time_ms: 100 },
    });
    assert.equal(timedOut.json.status, "UNKNOWN");
    assert.equal(timedOut.json.reason, "analysis_budget_exhausted");
    assert.equal(timedOut.json.safety.limits_only, true);
    assert.equal(timedOut.json.safety.sanitizer_probe_executed, false);

    const conflict = await postJson(stubServer.base, "/v1/compile", {
      ...unit("int main(void){return 0;}\n", "conflict.cp"),
      options: { mode: "safe", sanitizers: ["thread"] },
    });
    assert.equal(conflict.json.status, "UNSUPPORTED");
    assert.equal(conflict.json.reason, "documented_flag_conflict");
    assert.equal(conflict.json.safety.sanitizer_probe_executed, false);
  });

  test("stderr cut off by the output cap reports the backend log as truncated", async () => {
    const response = await postJson(stubServer.base, "/v1/check", {
      ...unit("int main(void){return 0;}\n", "chatty.cp"),
      options: { mode: "safe" },
      limits: { output_bytes: 1024 },
    });
    assert.equal(response.json.status, "UNKNOWN");
    assert.equal(response.json.reason, "output_limit_exceeded");
    assert.equal(response.json.backend_log_truncated, true);
    assert.ok(response.json.backend_log.length <= 1024);
  });
});

describe("e2e: concurrency and queue accounting", { skip: HAVE_TOOLCHAIN ? false : `no toolchain at ${TOOLCHAIN}` }, () => {
  let server;
  let stub;

  before(async () => {
    stub = writeStubToolchain();
    server = await startServer({ toolchain: stub.path, env: { CPLUS_API_MAX_JOBS: "1" } });
  });

  after(async () => {
    await server.stop();
  });

  test("a queued request is visible in the queue depth while the only worker is busy", async () => {
    const busy = postJson(server.base, "/v1/compile", { ...unit("int main(void){return 0;}\n", "slow.cp"), options: { mode: "safe" } });
    await sleep(200);
    const queued = postJson(server.base, "/v1/check", { ...unit(fixture("ok.cp")), options: { mode: "safe" } });
    await sleep(200);
    const during = await getJson(server.base, "/v1/health");
    const [compiled, checked] = await Promise.all([busy, queued]);
    assert.equal(during.json.queue.depth, 1, `expected one queued request, saw ${JSON.stringify(during.json.queue)}`);
    assert.match(during.json.checks.find((check) => check.name === "compile_workers").detail, /^1\/1 busy, 1 queued$/);
    assert.equal(compiled.json.status, "PASS");
    assert.equal(checked.json.status, "PASS");
    const settled = await getJson(server.base, "/v1/health");
    assert.equal(settled.json.queue.depth, 0);
    assert.match(settled.json.checks.find((check) => check.name === "compile_workers").detail, /^0\/1 busy, 0 queued$/);
  });

  test("a request cancelled while queued leaves the queue without ever running", async () => {
    const busy = postJson(server.base, "/v1/compile", { ...unit("int main(void){return 0;}\n", "slow.cp"), options: { mode: "safe" } });
    await sleep(200);
    const kept = postJson(server.base, "/v1/check", { ...unit(fixture("ok.cp")), options: { mode: "safe" } });
    await sleep(100);
    const dropped = postAndDisconnect(server.base, "/v1/compile", { ...unit(fixture("ok.cp")), options: { mode: "safe" } }, 700);
    await sleep(200);
    const both = await getJson(server.base, "/v1/health");
    assert.equal(both.json.queue.depth, 2, `two callers should be queued, saw ${JSON.stringify(both.json.queue)}`);
    assert.equal(await dropped, "disconnected");
    let during = null;
    for (let attempt = 0; attempt < 100; attempt += 1) {
      during = await getJson(server.base, "/v1/health");
      if (during.json.queue.depth === 1) break;
      await sleep(20);
    }
    assert.equal(during.json.queue.depth, 1, "only the disconnected caller should have left the queue");
    assert.match(
      during.json.checks.find((check) => check.name === "compile_workers").detail,
      /^1\/1 busy, 1 queued$/,
      "the surviving caller must still be queued behind the busy worker",
    );
    const [compiled, checked] = await Promise.all([busy, kept]);
    assert.equal(compiled.json.status, "PASS");
    assert.equal(checked.json.status, "PASS");
  });
});

describe("e2e: startup gates", { skip: HAVE_TOOLCHAIN ? false : `no toolchain at ${TOOLCHAIN}` }, () => {
  async function runToExit(args, env) {
    const child = spawn(process.execPath, [SERVICE_BIN, ...args], {
      cwd: SERVICE_DIR,
      env: { ...process.env, CPLUS_API_KEYS: "", ...env },
      stdio: ["ignore", "pipe", "pipe"],
    });
    let stderr = "";
    let stdout = "";
    child.stderr.on("data", (chunk) => {
      stderr += chunk;
    });
    child.stdout.on("data", (chunk) => {
      stdout += chunk;
    });
    const timer = setTimeout(() => child.kill("SIGKILL"), 10_000);
    const code = await new Promise((resolve) => child.once("exit", resolve));
    clearTimeout(timer);
    return { code, stderr, stdout };
  }

  test("--help exits 0 and documents the environment", async () => {
    const result = await runToExit(["--help"], {});
    assert.equal(result.code, 0);
    assert.match(result.stdout, /usage: cplus-api/);
    assert.match(result.stdout, /CPLUS_API_KEYS/);
  });

  test("refuses to start on a public interface without keys", async () => {
    const result = await runToExit(["--host", "0.0.0.0", "--port", "0"], {});
    assert.notEqual(result.code, 0);
    assert.match(result.stderr, /refusing to start: no CPLUS_API_KEYS/);
  });

  test("refuses to start on a public interface without an explicit execution choice", async () => {
    const result = await runToExit(["--host", "0.0.0.0", "--port", "0"], { CPLUS_API_KEYS: "alpha" });
    assert.notEqual(result.code, 0);
    assert.match(result.stderr, /CPLUS_API_EXECUTION=sandboxed or CPLUS_API_EXECUTION=disabled/);
  });

  test("refuses an unknown execution mode", async () => {
    const result = await runToExit(["--port", "0"], { CPLUS_API_EXECUTION: "maybe" });
    assert.notEqual(result.code, 0);
    assert.match(result.stderr, /CPLUS_API_EXECUTION=maybe is not one of/);
  });

  test("a public interface starts when the execution choice is explicit", async () => {
    const server = await startServer({ args: ["--host", "0.0.0.0"], env: { CPLUS_API_KEYS: "alpha", CPLUS_API_EXECUTION: "disabled" } });
    try {
      const health = await getJson(server.base, "/v1/health");
      assert.equal(health.status, 200);
      assert.equal(health.json.checks.find((check) => check.name === "execution_sandbox").status, "unavailable");
    } finally {
      await server.stop();
    }
  });
});
