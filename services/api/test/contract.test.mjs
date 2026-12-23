import assert from "node:assert/strict";
import { createHash } from "node:crypto";
import { existsSync, mkdirSync, readFileSync, writeFileSync } from "node:fs";
import { once } from "node:events";
import net from "node:net";
import path from "node:path";
import { after, before, describe, test } from "node:test";
import { fileURLToPath } from "node:url";
import { loadConfig } from "../src/config.js";
import { createServer } from "../src/server.js";

const here = path.dirname(fileURLToPath(import.meta.url));
const REPO_ROOT = path.resolve(here, "../../..");
const TOOLCHAIN = process.env.CPLUS_API_TOOLCHAIN ?? path.join(REPO_ROOT, "build", "c+");
const HAVE_TOOLCHAIN = existsSync(TOOLCHAIN);
const OUT = path.join(here, ".out");
const CAPTURES = [];

function read(name) {
  return readFileSync(path.join(here, "fixtures", name), "utf8");
}

function baseUrl(server) {
  const { port } = server.address();
  return `http://127.0.0.1:${port}`;
}

async function call(server, method, pathname, { body, headers = {}, raw = false } = {}) {
  const response = await fetch(baseUrl(server) + pathname, {
    method,
    headers: { "content-type": "application/json", ...headers },
    body: body === undefined ? undefined : typeof body === "string" ? body : JSON.stringify(body),
  });
  const text = await response.text();
  let parsed = null;
  try {
    parsed = JSON.parse(text);
  } catch {
    parsed = null;
  }
  if (raw) return { status: response.status, headers: response.headers, text, json: parsed };
  return { status: response.status, headers: response.headers, json: parsed, text };
}

function capture(name, schema, response) {
  CAPTURES.push({ name, schema, status: response.status, body: response.json });
}

function request(source = read("ok.cp"), options = { mode: "safe" }, extra = {}) {
  return { source: { content: source, filename: "main.cp" }, options, ...extra };
}

describe("C+ compiler API stage 1", { skip: HAVE_TOOLCHAIN ? false : `no toolchain at ${TOOLCHAIN}` }, () => {
  let server;
  let secureServer;

  before(async () => {
    mkdirSync(OUT, { recursive: true });
    // Execution is exercised end to end in e2e.test.mjs; these contract tests
    // pin the compile path and the NOT_RUN safety property with execution off.
    const config = loadConfig({
      host: "127.0.0.1",
      port: 0,
      toolchain: TOOLCHAIN,
      artifactDir: path.join(OUT, "artifacts"),
      maxConcurrentJobs: 2,
      execution: "disabled",
    });
    server = createServer(config);
    server.listen(0, "127.0.0.1");
    await once(server, "listening");

    const secure = loadConfig({
      host: "127.0.0.1",
      port: 0,
      toolchain: TOOLCHAIN,
      artifactDir: path.join(OUT, "artifacts-secure"),
      execution: "disabled",
    });
    secure.authMode = "keys";
    secure.keys = new Set(["test-key"]);
    secureServer = createServer(secure);
    secureServer.listen(0, "127.0.0.1");
    await once(secureServer, "listening");
  });

  after(async () => {
    writeFileSync(path.join(OUT, "manifest.json"), JSON.stringify(CAPTURES, null, 2));
    await new Promise((resolve) => server.close(resolve));
    await new Promise((resolve) => secureServer.close(resolve));
  });

  test("GET /v1/version reports capabilities and no execution", async () => {
    const response = await call(server, "GET", "/v1/version");
    assert.equal(response.status, 200);
    assert.equal(response.json.api.prefix, "/v1");
    assert.match(response.json.compiler.compiler.version, /^C\+/);
    assert.deepEqual(response.json.capabilities.targets, ["native_host"]);
    assert.deepEqual(response.json.capabilities.execution.runnable_targets, []);
    assert.equal(response.json.capabilities.execution.native, "disabled");
    capture("version", "VersionInfo", response);
  });

  test("GET /v1/health reports dependencies", async () => {
    const response = await call(server, "GET", "/v1/health");
    assert.equal(response.status, 200);
    assert.ok(["ok", "degraded", "unavailable"].includes(response.json.status));
    const names = response.json.checks.map((check) => check.name);
    assert.ok(names.includes("toolchain"));
    assert.ok(names.includes("execution_sandbox"));
    const sandbox = response.json.checks.find((check) => check.name === "execution_sandbox");
    assert.equal(sandbox.status, "unavailable");
    capture("health", "HealthInfo", response);
  });

  test("POST /v1/check returns PASS for a valid program", async () => {
    const response = await call(server, "POST", "/v1/check", { body: request() });
    assert.equal(response.status, 200);
    assert.equal(response.json.status, "PASS");
    assert.equal(response.json.diagnostics.length, 0);
    assert.equal(response.json.safety.memory_safety_checked, true);
    assert.equal(response.json.safety.warnings_as_errors, true);
    capture("check-pass", "CheckResult", response);
  });

  test("POST /v1/check returns FAIL with structured diagnostics", async () => {
    const response = await call(server, "POST", "/v1/check", { body: request(read("bounds.cp")), headers: {} });
    assert.equal(response.status, 200);
    assert.equal(response.json.status, "FAIL");
    assert.ok(response.json.diagnostics.length > 0);
    const errors = response.json.diagnostics.filter((d) => d.severity === "error");
    assert.ok(errors.length > 0);
    assert.ok(errors.every((d) => typeof d.message === "string" && d.message.length > 0));
    assert.ok(errors.every((d) => ["cplus_frontend", "backend", "driver"].includes(d.origin)));
    capture("check-fail", "CheckResult", response);
  });

  test("POST /v1/compile returns a downloadable artifact with a matching digest", async () => {
    const response = await call(server, "POST", "/v1/compile", { body: request() });
    assert.equal(response.status, 200);
    assert.equal(response.json.status, "PASS");
    assert.ok(response.json.artifact, "PASS must carry an artifact");
    assert.equal(response.json.artifact.target, "native_host");
    capture("compile-pass", "CompileResult", response);

    const artifact = await fetch(baseUrl(server) + `/v1/artifacts/${response.json.artifact.artifact_id}`);
    assert.equal(artifact.status, 200);
    assert.equal(artifact.headers.get("x-artifact-sha256"), response.json.artifact.sha256);
    const bytes = Buffer.from(await artifact.arrayBuffer());
    assert.equal(bytes.length, response.json.artifact.size_bytes);
    assert.equal(createHash("sha256").update(bytes).digest("hex"), response.json.artifact.sha256);
    assert.equal(artifact.headers.get("cache-control"), "private, no-store");
  });

  test("POST /v1/compile lowered_c returns the lowered source inline", async () => {
    const response = await call(server, "POST", "/v1/compile", { body: request(read("ok.cp"), { mode: "safe" }, { emit: "lowered_c" }) });
    assert.equal(response.status, 200);
    assert.equal(response.json.status, "PASS");
    assert.equal(response.json.artifact.kind, "lowered_c");
    assert.ok(typeof response.json.artifact.inline_text === "string" && response.json.artifact.inline_text.length > 0);
    capture("compile-lowered", "CompileResult", response);
  });

  test("POST /v1/run compiles but never executes", async () => {
    const marker = path.join(OUT, `marker-${process.pid}.txt`);
    const source = read("marker.c").replace("@MARKER@", marker);
    const response = await call(server, "POST", "/v1/run", { body: request(source) });
    assert.equal(response.status, 200);
    assert.equal(response.json.execution.status, "NOT_RUN");
    assert.equal(response.json.execution.reason, "native_execution_disabled");
    assert.equal(response.json.execution.exit_code, null);
    assert.equal(response.json.execution.stdout, "");
    assert.equal(response.json.execution.isolation, "none_compile_only");
    assert.equal(existsSync(marker), false, "the submitted program must not have run");
    capture("run-native", "RunResult", response);
  });

  test("POST /v1/run rejects the wasm target as UNSUPPORTED", async () => {
    const response = await call(server, "POST", "/v1/run", { body: request(read("ok.cp"), { mode: "safe" }, { target: "wasm32-wasi" }) });
    assert.equal(response.status, 200);
    assert.equal(response.json.compile.status, "UNSUPPORTED");
    assert.equal(response.json.compile.reason, "target_unavailable");
    assert.equal(response.json.execution.reason, "target_not_runnable");
  });

  test("the request schema is closed and reports field pointers", async () => {
    const unknown = await call(server, "POST", "/v1/check", { body: { ...request(), flags: ["-O3"] } });
    assert.equal(unknown.status, 422);
    assert.equal(unknown.json.type, "urn:cplus:problem:unprocessable-request");
    assert.ok(unknown.json.errors.some((e) => e.location === "/flags"));
    capture("problem-unprocessable", "Problem", unknown);

    const traversal = await call(server, "POST", "/v1/check", {
      body: { source: { content: "int main(void){return 0;}\n", filename: "../../etc/passwd" }, options: { mode: "safe" } },
    });
    assert.equal(traversal.status, 422);
    assert.ok(traversal.json.errors.some((e) => e.location === "/source/filename"));

    const conflict = await call(server, "POST", "/v1/check", {
      body: { source: { content: "int main(void){return 0;}\n" }, options: { mode: "legacy_c", strict: true } },
    });
    assert.equal(conflict.status, 422);
    assert.ok(conflict.json.errors.some((e) => e.location === "/options/strict"));

    const warningConflict = await call(server, "POST", "/v1/check", {
      body: { source: { content: "int main(void){return 0;}\n" }, options: { mode: "safe", strict: true, warnings_as_errors: false } },
    });
    assert.equal(warningConflict.status, 422);
    assert.equal(warningConflict.json.type, "urn:cplus:problem:unprocessable-request");
    assert.ok(warningConflict.json.errors.some((e) => e.location === "/options/warnings_as_errors"));
    capture("problem-unprocessable-warnings", "Problem", warningConflict);

    const warningType = await call(server, "POST", "/v1/check", {
      body: { source: { content: "int main(void){return 0;}\n" }, options: { mode: "safe", warnings_as_errors: "no" } },
    });
    assert.equal(warningType.status, 422);
    assert.ok(warningType.json.errors.some((e) => e.location === "/options/warnings_as_errors"));

    const injection = await call(server, "POST", "/v1/compile", {
      body: { source: { content: "int main(void){return 0;}\n" }, options: { mode: "safe", defines: ["-include evil.h"] } },
    });
    assert.equal(injection.status, 422);
    assert.ok(injection.json.errors.some((e) => e.location === "/options/defines/0"));
  });

  test("an unavailable sanitizer is UNSUPPORTED, not FAIL", async () => {
    const response = await call(server, "POST", "/v1/compile", {
      body: request(read("ok.cp"), { mode: "safe", sanitizers: ["memory"] }),
    });
    assert.equal(response.status, 200);
    if (response.json.status === "UNSUPPORTED") {
      assert.equal(response.json.reason, "sanitizer_unavailable_on_host");
      assert.equal(response.json.artifact, null);
      assert.equal(response.json.safety.memory_safety_checked, false);
      capture("compile-unsupported", "CompileResult", response);
    } else {
      assert.equal(response.json.status, "PASS");
      assert.equal(response.json.safety.sanitizer_probe_executed, true);
    }
  });

  test("transport errors are distinguishable from verdicts", async () => {
    const badJson = await call(server, "POST", "/v1/check", { body: "{" });
    assert.equal(badJson.status, 400);
    assert.equal(badJson.json.type, "urn:cplus:problem:invalid-json");

    const wrongType = await call(server, "POST", "/v1/check", { body: request(), headers: { "content-type": "text/plain" } });
    assert.equal(wrongType.status, 415);

    const oversized = await call(server, "POST", "/v1/check", {
      body: { source: { content: "x".repeat(2 * 1024 * 1024) }, options: { mode: "safe" } },
    });
    assert.equal(oversized.status, 413);

    const missing = await call(server, "GET", "/v1/artifacts/0123456789abcdef0123456789abcdef");
    assert.equal(missing.status, 404);
    assert.equal(missing.json.type, "urn:cplus:problem:artifact-not-found");

    const wrongMethod = await call(server, "GET", "/v1/check");
    assert.equal(wrongMethod.status, 405);

    const unknownRoute = await call(server, "GET", "/v1/nope");
    assert.equal(unknownRoute.status, 404);
  });

  test("bearer auth is enforced when keys are configured", async () => {
    const anonymous = await call(secureServer, "POST", "/v1/check", { body: request() });
    assert.equal(anonymous.status, 401);
    assert.equal(anonymous.json.type, "urn:cplus:problem:unauthenticated");

    const bad = await call(secureServer, "POST", "/v1/check", { body: request(), headers: { authorization: "Bearer nope" } });
    assert.equal(bad.status, 401);

    const ok = await call(secureServer, "POST", "/v1/check", { body: request(), headers: { authorization: "Bearer test-key" } });
    assert.equal(ok.status, 200);
    assert.equal(ok.json.status, "PASS");
  });

  test("a wall-clock budget smaller than a compile yields a non-verdict, never FAIL", async () => {
    const response = await call(server, "POST", "/v1/check", {
      body: request(read("ok.cp"), { mode: "safe" }, { limits: { wall_time_ms: 100 } }),
    });
    assert.equal(response.status, 200);
    assert.ok(["PASS", "UNKNOWN"].includes(response.json.status), `unexpected status ${response.json.status}`);
    if (response.json.status === "UNKNOWN") {
      assert.equal(response.json.reason, "analysis_budget_exhausted");
      assert.equal(response.json.safety.memory_safety_checked, false);
      assert.equal(response.json.safety.limits_only, true);
    }
  });

  test("client disconnect cancels the worker and leaves the service healthy", async () => {
    // `fetch`'s AbortController stops waiting but leaves the socket open, and
    // whether the compile is still running at that moment depends on the host.
    // A raw socket destroyed mid-request is a real disconnect on every host.
    const payload = JSON.stringify(request(read("spin.c")));
    await new Promise((resolve, reject) => {
      const socket = net.connect(new URL(baseUrl(server)).port, "127.0.0.1", () => {
        socket.write(
          `POST /v1/check HTTP/1.1\r\nHost: ${new URL(baseUrl(server)).host}\r\n` +
            `Content-Type: application/json\r\nContent-Length: ${Buffer.byteLength(payload)}\r\n\r\n${payload}`,
        );
        setTimeout(() => {
          socket.destroy();
          resolve();
        }, 100);
      });
      socket.on("error", reject);
    });
    await new Promise((resolve) => setTimeout(resolve, 400));
    const health = await call(server, "GET", "/v1/health");
    assert.equal(health.status, 200);
    assert.ok(health.json.checks.find((check) => check.name === "compile_workers").status !== "unavailable");
    const afterwards = await call(server, "POST", "/v1/check", { body: request(read("ok.cp")) });
    assert.equal(afterwards.json.status, "PASS", "the service keeps serving after a caller vanished");
  });
});
