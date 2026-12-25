import assert from "node:assert/strict";
import { once } from "node:events";
import { chmodSync, existsSync, rmSync } from "node:fs";
import http from "node:http";
import net from "node:net";
import os from "node:os";
import path from "node:path";
import { test } from "node:test";
import { ArtifactStore } from "../src/artifacts.js";
import { loadConfig } from "../src/config.js";
import { parseDiagnostics } from "../src/diagnostics.js";
import { classifyExecution } from "../src/executor.js";
import { problems } from "../src/problem.js";
import { createServer } from "../src/server.js";
import { runToolchain } from "../src/toolchain.js";

function tmpdir(name) {
  return path.join(os.tmpdir(), `cplus-unit-${name}-${process.pid}`);
}

function sleep(ms) {
  return new Promise((resolve) => setTimeout(resolve, ms));
}

test("diagnostics stop at the documented ceiling and say how many were dropped", () => {
  const lines = Array.from({ length: 250 }, (_, index) => `main.cp:${index + 1}:1: error: [CPLUS-BOUNDS] problem ${index}`);
  const parsed = parseDiagnostics(lines.join("\n"));
  assert.equal(parsed.diagnostics.length, 200);
  assert.equal(parsed.omitted, 50);
  assert.equal(parsed.truncated, true);
  assert.equal(parsed.hadError, true);
});

test("the artifact store reclaims expired entries and reports every state", async () => {
  const dir = tmpdir("artifacts");
  const store = new ArtifactStore({ dir, ttlMs: 300 });
  try {
    const entry = store.put({ bytes: Buffer.from("hello"), kind: "lowered_c", target: "native_host" });
    assert.equal(store.get(entry.artifact_id).status, "ok");
    assert.equal(store.get("0".repeat(32)).status, "missing");
    const gone = new ArtifactStore({ dir: tmpdir("gone-store"), ttlMs: 1000 });
    rmSync(gone.dir, { recursive: true, force: true });
    assert.equal(gone.writable(), false);
    assert.equal(store.descriptor(entry).inline_text, null);
    assert.equal(store.writable(), true);
    await sleep(350);
    assert.equal(store.sweep(), 1);
    assert.deepEqual(store.get(entry.artifact_id), { status: "missing" });
    assert.equal(store.sweep(), 0);
  } finally {
    store.close();
  }
});

test("an expired artifact is reported as expired and its file is removed on read", async () => {
  const dir = tmpdir("expiring");
  const store = new ArtifactStore({ dir, ttlMs: 50 });
  try {
    const entry = store.put({ bytes: Buffer.from("gone"), kind: "executable", target: "native_host" });
    await sleep(80);
    assert.deepEqual(store.get(entry.artifact_id), { status: "expired" });
    assert.equal(existsSync(path.join(dir, entry.artifact_id)), false);
  } finally {
    store.close();
  }
});

test("an artifact file that cannot be removed is swept later, not fatal", () => {
  const dir = tmpdir("locked");
  const store = new ArtifactStore({ dir, ttlMs: 60_000 });
  const entry = store.put({ bytes: Buffer.from("x"), kind: "object", target: "native_host" });
  chmodSync(dir, 0o500);
  try {
    store.discard(entry.artifact_id);
    assert.equal(store.writable(), true);
  } finally {
    chmodSync(dir, 0o700);
  }
  assert.equal(existsSync(path.join(dir, entry.artifact_id)), true, "the file survives a failed unlink");
  chmodSync(dir, 0o500);
  store.close();
  chmodSync(dir, 0o700);
  rmSync(dir, { recursive: true, force: true });
});

test("the default toolchain is the repository build and the TTL comes from the documented constant", () => {
  const config = loadConfig({ port: 0 });
  const repoRoot = path.resolve(path.dirname(new URL(import.meta.url).pathname), "../../..");
  assert.equal(config.toolchain, path.join(repoRoot, "build", "c+"));
  assert.equal(config.executionEnabled, true);
  assert.equal(config.artifactTtlMs, 600_000);
  assert.equal(config.maxConcurrentJobs, 2);
  assert.equal(config.authMode, "dev");
});

test("configuration gates refuse unknown execution modes and non-loopback default binds", () => {
  const previous = { keys: process.env.CPLUS_API_KEYS, execution: process.env.CPLUS_API_EXECUTION, host: process.env.CPLUS_API_HOST };
  try {
    delete process.env.CPLUS_API_EXECUTION;
    delete process.env.CPLUS_API_HOST;
    delete process.env.CPLUS_API_KEYS;

    process.env.CPLUS_API_EXECUTION = "always";
    assert.throws(() => loadConfig({ port: 0 }), /CPLUS_API_EXECUTION=always is not one of/);

    delete process.env.CPLUS_API_EXECUTION;
    process.env.CPLUS_API_KEYS = "alpha";
    assert.throws(() => loadConfig({ port: 0, host: "0.0.0.0" }), /explicit CPLUS_API_EXECUTION/);

    assert.equal(loadConfig({ port: 0, host: "0.0.0.0", execution: "disabled" }).executionEnabled, false);

    delete process.env.CPLUS_API_KEYS;
    const loopback = loadConfig({ port: 0 });
    assert.equal(loopback.executionMode, loopback.sandbox.available ? "sandboxed" : "local");
    assert.equal(loadConfig({ port: 0, execution: "disabled" }).executionEnabled, false);

    process.env.CPLUS_API_EXECUTION = "disabled";
    assert.equal(loadConfig({ port: 0 }).executionEnabled, false);

    process.env.CPLUS_API_KEYS = "alpha,bravo";
    delete process.env.CPLUS_API_EXECUTION;
    assert.equal(loadConfig({ port: 0 }).executionEnabled, false, "a keyed loopback deployment stays compile-only by default");
  } finally {
    for (const [key, name] of [
      [previous.keys, "CPLUS_API_KEYS"],
      [previous.execution, "CPLUS_API_EXECUTION"],
      [previous.host, "CPLUS_API_HOST"],
    ]) {
      if (key === undefined) delete process.env[name];
      else process.env[name] = key;
    }
  }
});

test("every documented problem maps to its contract status and slug", () => {
  const catalogue = [
    [problems.invalidJson("d"), 400, "invalid-json", false],
    [problems.unauthenticated(), 401, "unauthenticated", false],
    [problems.forbidden("d"), 403, "forbidden", false],
    [problems.tooLarge("d"), 413, "payload-too-large", false],
    [problems.unsupportedMediaType(), 415, "unsupported-media-type", false],
    [problems.unprocessable([{ location: "/x", message: "no" }]), 422, "unprocessable-request", false],
    [problems.rateLimited("d"), 429, "rate-limited", true],
    [problems.compileRateLimited("d"), 429, "compile-rate-limited", true],
    [problems.executionRateLimited("d"), 429, "execution-rate-limited", true],
    [problems.concurrencyLimited(4), 429, "concurrency-limited", true],
    [problems.notFound(), 404, "artifact-not-found", false],
    [problems.gone(), 410, "artifact-expired", false],
    [problems.workerUnavailable("d"), 503, "worker-unavailable", false],
    [problems.internal("d"), 500, "internal-error", true],
  ];
  for (const [error, status, slug, retryable] of catalogue) {
    assert.equal(error.status, status);
    assert.equal(error.slug, slug);
    assert.equal(error.retryable, retryable);
    const body = error.toJSON("req_0123456789abcdef01234567");
    assert.equal(body.type, `urn:cplus:problem:${slug}`);
    assert.equal(body.request_id, "req_0123456789abcdef01234567");
    assert.equal(body.instance, body.request_id);
  }
  assert.equal(problems.rateLimited("d").toJSON("req_0123456789abcdef01234567").retryAfterSeconds, undefined);
});

test("execution classification covers every documented ending", () => {
  const clean = { code: 0, signal: null, timedOut: false, aborted: false, outputExceeded: false, durationMs: 5 };
  assert.deepEqual(classifyExecution(clean), {
    status: "EXITED",
    reason: null,
    exit_code: 0,
    signal: null,
    timed_out_at_ms: null,
    limit_kind: null,
  });
  assert.equal(classifyExecution({ ...clean, code: 3 }).exit_code, 3);
  assert.equal(classifyExecution({ ...clean, signal: "SIGSEGV", code: null }).status, "SIGNALED");
  assert.equal(classifyExecution({ ...clean, signal: "SIGSEGV", code: null }).signal, "SIGSEGV");
  assert.equal(classifyExecution({ ...clean, aborted: true }).status, "CANCELLED");
  const timedOut = classifyExecution({ ...clean, timedOut: true });
  assert.equal(timedOut.status, "TIMEOUT");
  assert.equal(timedOut.timed_out_at_ms, 5);
  const flood = classifyExecution({ ...clean, outputExceeded: true });
  assert.equal(flood.status, "RESOURCE_EXCEEDED");
  assert.equal(flood.limit_kind, "output_bytes");
  const fileSize = classifyExecution({ ...clean, signal: "SIGXFSZ", code: null });
  assert.equal(fileSize.limit_kind, "file_size");
  const cpuSignal = classifyExecution({ ...clean, signal: "SIGXCPU", code: null });
  assert.equal(cpuSignal.limit_kind, "cpu_time");
  const cpuKill = classifyExecution({ ...clean, signal: "SIGKILL", code: null }, { cpuTimeEnforced: true });
  assert.equal(cpuKill.limit_kind, "cpu_time");
  const plainKill = classifyExecution({ ...clean, signal: "SIGKILL", code: null }, { cpuTimeEnforced: false });
  assert.equal(plainKill.status, "SIGNALED");
});

test("a spawn that cannot even be attempted rejects instead of throwing", async () => {
  await assert.rejects(
    runToolchain({ executable: "/bin/echo", args: [], cwd: 42, timeoutMs: 100, maxOutputBytes: 1024 }),
    /path|argument|option/i,
  );
});

test("aborting a running worker kills its group and settles as aborted", async () => {
  const controller = new AbortController();
  const pending = runToolchain({
    executable: "/bin/sh",
    args: ["-c", "sleep 5"],
    cwd: os.tmpdir(),
    timeoutMs: 10_000,
    maxOutputBytes: 1024,
    signal: controller.signal,
  });
  setTimeout(() => controller.abort(), 50);
  const run = await pending;
  assert.equal(run.aborted, true);
  assert.equal(run.timedOut, false);
});

test("output past the cap is truncated and the worker is stopped", async () => {
  const run = await runToolchain({
    executable: "/bin/sh",
    args: ["-c", "head -c 400000 /dev/zero"],
    cwd: os.tmpdir(),
    timeoutMs: 10_000,
    maxOutputBytes: 1024,
  });
  assert.equal(run.outputExceeded, true);
  assert.equal(run.stdoutTruncated, true);
  assert.equal(Buffer.byteLength(run.stdout), 1024);
});

test("an unexpected failure inside a route is a 500 problem, never a crash", async () => {
  const config = loadConfig({ host: "127.0.0.1", port: 0, toolchain: "/bin/true", artifactDir: tmpdir("fake") });
  const service = {
    admit: () => true,
    release: () => {},
    close: () => {},
    check: async () => {
      throw new Error("boom");
    },
  };
  const server = createServer(config, service);
  server.listen(0, "127.0.0.1");
  await once(server, "listening");
  const { port } = server.address();
  try {
    const response = await fetch(`http://127.0.0.1:${port}/v1/check`, {
      method: "POST",
      headers: { "content-type": "application/json" },
      body: "{}",
    });
    assert.equal(response.status, 500);
    const body = await response.json();
    assert.equal(body.type, "urn:cplus:problem:internal-error");
    assert.equal(body.detail, "boom");
  } finally {
    await new Promise((resolve) => server.close(resolve));
  }
});

test("an oversized chunked body without a declared length is 413", async () => {
  const config = loadConfig({ host: "127.0.0.1", port: 0, toolchain: "/bin/true", artifactDir: tmpdir("chunked") });
  const service = { admit: () => true, release: () => {}, close: () => {}, check: async () => ({ status: "PASS" }) };
  const server = createServer(config, service);
  server.listen(0, "127.0.0.1");
  await once(server, "listening");
  const { port } = server.address();
  try {
    const reply = await new Promise((resolve) => {
      const socket = net.connect(port, "127.0.0.1", () => {
        socket.write(
          "POST /v1/check HTTP/1.1\r\n" +
            "Host: 127.0.0.1\r\n" +
            "Content-Type: application/json\r\n" +
            "Transfer-Encoding: chunked\r\n" +
            "Connection: close\r\n\r\n",
        );
        const chunk = `4000\r\n${" ".repeat(0x4000)}\r\n`;
        for (let index = 0; index < 90; index += 1) socket.write(chunk);
        socket.write("0\r\n\r\n");
      });
      let text = "";
      socket.on("data", (data) => {
        text += data.toString("latin1");
      });
      socket.on("error", () => {});
      socket.on("close", () => resolve(text));
    });
    const [statusLine] = reply.split("\r\n");
    const body = JSON.parse(reply.split("\r\n\r\n")[1]);
    assert.match(statusLine, /^HTTP\/1\.1 413 /);
    assert.equal(body.type, "urn:cplus:problem:payload-too-large");
  } finally {
    await new Promise((resolve) => server.close(resolve));
  }
});

test("a malformed Host header is ignored instead of throwing before routing", async () => {
  const config = loadConfig({ host: "127.0.0.1", port: 0, toolchain: "/bin/true", artifactDir: tmpdir("hostile-host") });
  const service = { admit: () => true, release: () => {}, close: () => {}, check: async () => ({ status: "PASS" }) };
  const server = createServer(config, service);
  server.listen(0, "127.0.0.1");
  await once(server, "listening");
  const { port } = server.address();
  try {
    const reply = await new Promise((resolve) => {
      const socket = net.connect(port, "127.0.0.1", () => {
        socket.write(
          "POST /v1/check HTTP/1.1\r\nHost: [\r\nContent-Type: application/json\r\nContent-Length: 2\r\nConnection: close\r\n\r\n{}",
        );
      });
      let text = "";
      socket.on("data", (chunk) => {
        text += chunk;
      });
      socket.on("end", () => resolve(text));
      socket.on("error", () => resolve(text));
    });
    assert.match(reply, /^HTTP\/1\.1 200/);
    assert.equal(server.listening, true);
  } finally {
    await new Promise((resolve) => server.close(resolve));
  }
});

test("a media type that only starts with application/json is 415", async () => {
  const config = loadConfig({ host: "127.0.0.1", port: 0, toolchain: "/bin/true", artifactDir: tmpdir("jsonp") });
  let called = 0;
  const service = {
    admit: () => true,
    release: () => {},
    close: () => {},
    check: async () => {
      called += 1;
      return { status: "PASS" };
    },
  };
  const server = createServer(config, service);
  server.listen(0, "127.0.0.1");
  await once(server, "listening");
  const { port } = server.address();
  try {
    const response = await fetch(`http://127.0.0.1:${port}/v1/check`, {
      method: "POST",
      headers: { "content-type": "application/jsonp" },
      body: "{}",
    });
    assert.equal(response.status, 415);
    assert.equal((await response.json()).type, "urn:cplus:problem:unsupported-media-type");
    assert.equal(called, 0);
  } finally {
    await new Promise((resolve) => server.close(resolve));
  }
});
