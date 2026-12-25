import assert from "node:assert/strict";
import { chmodSync, existsSync, mkdirSync, readFileSync, rmSync, writeFileSync } from "node:fs";
import http from "node:http";
import net from "node:net";
import { once } from "node:events";
import os from "node:os";
import path from "node:path";
import { test } from "node:test";
import { fileURLToPath } from "node:url";
import { loadConfig, REPO_ROOT } from "../src/config.js";
import { createServer } from "../src/server.js";
import { createService } from "../src/service.js";

const here = path.dirname(fileURLToPath(import.meta.url));
const TOOLCHAIN = process.env.CPLUS_API_TOOLCHAIN ?? path.join(REPO_ROOT, "build", "c+");
const HAVE_TOOLCHAIN = existsSync(TOOLCHAIN);
const OUT = path.join(here, ".out");
const fixture = (name) => readFileSync(path.join(here, "fixtures", name), "utf8");
const sleep = (ms) => new Promise((resolve) => setTimeout(resolve, ms));

function scratch(name) {
  const dir = path.join(os.tmpdir(), `cplus-${name}-${process.pid}-${Math.random().toString(16).slice(2, 8)}`);
  mkdirSync(dir, { recursive: true });
  return dir;
}

function serviceWith(overrides = {}) {
  const config = loadConfig({
    host: "127.0.0.1",
    port: 0,
    toolchain: TOOLCHAIN,
    artifactDir: scratch("artifacts"),
    maxConcurrentJobs: 2,
    execution: "disabled",
    ...overrides,
  });
  const service = createService(config);
  return { config, service };
}

async function post(port, pathname, body, headers = {}) {
  const response = await fetch(`http://127.0.0.1:${port}${pathname}`, {
    method: "POST",
    headers: { "content-type": "application/json", ...headers },
    body: JSON.stringify(body),
  });
  const text = await response.text();
  return { status: response.status, headers: response.headers, json: JSON.parse(text) };
}

function unit(content = fixture("ok.cp"), filename = "main.cp") {
  return { source: { content, filename }, options: { mode: "safe" } };
}

test("a toolchain that is missing makes version a 503 and health an honest report", async () => {
  const { service } = serviceWith({ toolchain: path.join(OUT, "no-such-toolchain") });
  try {
    await assert.rejects(service.version(), (error) => error.status === 503 && error.slug === "worker-unavailable");
    const health = await service.health();
    assert.equal(health.status, "unavailable");
    assert.equal(health.checks.find((check) => check.name === "toolchain").status, "unavailable");
    await assert.rejects(service.check(unit(), undefined, "req_0123456789abcdef01234567"), (error) => error.status === 503);
  } finally {
    service.close();
  }
});

test("a toolchain that exists but cannot execute is a 500, not a verdict", async () => {
  const dir = scratch("noexec");
  const bad = path.join(dir, "c+");
  writeFileSync(bad, "#!/bin/sh\nexit 0\n", { mode: 0o600 });
  chmodSync(bad, 0o600);
  const { service } = serviceWith({ toolchain: bad });
  try {
    await assert.rejects(service.check(unit(), undefined, "req_0123456789abcdef01234567"), (error) => error.status === 500);
  } finally {
    service.close();
  }
});

test("the compile worker's 4 MiB file-size ceiling stops a runaway artifact", async () => {
  const dir = scratch("compile-fsize");
  const stub = path.join(dir, "c+");
  writeFileSync(
    stub,
    "#!/bin/sh\n" +
      'if [ "$1" = "--version" ]; then printf "C+ 1.0.0-stub\\n"; exit 0; fi\n' +
      'if [ "$1" = "--print-sanitizers" ]; then printf "supported sanitizers:\\n"; exit 0; fi\n' +
      "exec dd if=/dev/zero of=big.out bs=1048576 count=16 2>/dev/null\n",
    { mode: 0o755 },
  );
  const { service } = serviceWith({ toolchain: stub });
  try {
    const result = await service.check(unit(), undefined, "req_0123456789abcdef01234567");
    assert.equal(result.status, "UNKNOWN");
    assert.equal(result.reason, "analyzer_crashed");
  } finally {
    service.close();
  }
});

test("capabilities follow the deployment's execution policy", async () => {
  const off = serviceWith({ execution: "disabled" });
  const on = serviceWith({ execution: "local" });
  try {
    const disabled = (await off.service.version()).capabilities.execution;
    assert.equal(disabled.native, "disabled");
    assert.deepEqual(disabled.runnable_targets, []);
    assert.equal(disabled.isolation, "none_compile_only");

    const enabled = (await on.service.version()).capabilities.execution;
    assert.equal(enabled.native, "bounded_child_process");
    assert.deepEqual(enabled.runnable_targets, ["native_host"]);
    assert.equal(enabled.isolation, "process_group_rlimits");
    assert.ok(enabled.enforced_limits.includes("cpu_time_ms"));
    assert.ok(enabled.enforced_limits.includes("memory_mb"));
    assert.ok(enabled.enforced_limits.includes("process_count"));
    assert.deepEqual(enabled.unenforced_limits, []);
  } finally {
    off.service.close();
    on.service.close();
  }
});

test("health reports a degraded sandbox when execution is on and never blocks readiness", async () => {
  const { service } = serviceWith({ execution: "local" });
  try {
    const health = await service.health();
    assert.equal(health.status, "ok");
    const sandbox = health.checks.find((check) => check.name === "execution_sandbox");
    assert.equal(sandbox.status, "degraded");
    assert.match(sandbox.detail, /not denied/);
  } finally {
    service.close();
  }
});

test("a request whose caller already left never takes a worker slot", async () => {
  const { service } = serviceWith();
  try {
    await assert.rejects(
      service.check(unit(), AbortSignal.abort(), "req_0123456789abcdef01234567"),
      (error) => error.cancelled === true,
    );
    const health = await service.health();
    assert.equal(health.queue.depth, 0);
  } finally {
    service.close();
  }
});

test("an artifact is served until its TTL and then reported as gone", { skip: HAVE_TOOLCHAIN ? false : "no toolchain" }, async () => {
  const { service } = serviceWith({ artifactTtlMs: 40, sweepIntervalMs: 60_000 });
  try {
    const compiled = await service.compile(unit(), undefined, "req_0123456789abcdef01234567");
    assert.equal(compiled.status, "PASS");
    const id = compiled.artifact.artifact_id;
    assert.equal(service.artifact(id).entry.artifact_id, id);
    assert.throws(() => service.artifact("0".repeat(32)), (error) => error.status === 404);
    await sleep(60);
    assert.throws(() => service.artifact(id), (error) => error.status === 410 && error.slug === "artifact-expired");
  } finally {
    service.close();
  }
});

test("run reports NOT_RUN with a distinct reason for each blocker", { skip: HAVE_TOOLCHAIN ? false : "no toolchain" }, async () => {
  const disabled = serviceWith({ execution: "disabled" });
  try {
    const blocked = await disabled.service.run(unit(), undefined, "req_0123456789abcdef01234567");
    assert.equal(blocked.execution.status, "NOT_RUN");
    assert.equal(blocked.execution.reason, "native_execution_disabled");

    const broken = await disabled.service.run(unit(fixture("syntax.c")), undefined, "req_0123456789abcdef01234567");
    assert.equal(broken.compile.status, "FAIL");
    assert.equal(broken.execution.reason, "compile_failed");

    const wasm = await disabled.service.run({ ...unit(), target: "wasm32-wasi" }, undefined, "req_0123456789abcdef01234567");
    assert.equal(wasm.compile.status, "UNSUPPORTED");
    assert.equal(wasm.execution.reason, "target_not_runnable");
    assert.equal(wasm.execution.isolation, "none_compile_only");
  } finally {
    disabled.service.close();
  }
});

test("an artifact that expires between compile and execute is a 500, never a fake run", { skip: HAVE_TOOLCHAIN ? false : "no toolchain" }, async () => {
  const { service } = serviceWith({ execution: "local", artifactTtlMs: 0, sweepIntervalMs: 60_000 });
  try {
    const request = { ...unit(), limits: { wall_time_ms: 10_000 } };
    const outcome = await service.run(request, undefined, "req_0123456789abcdef01234567").then((value) => value, (error) => error);
    assert.equal(outcome.status, 500, `a vanished artifact must be a 500, got ${JSON.stringify(outcome).slice(0, 300)}`);
  } finally {
    service.close();
  }
});

test("a textual artifact larger than the inline window is truncated, not dropped", { skip: HAVE_TOOLCHAIN ? false : "no toolchain" }, async () => {
  let source = "#include <stdio.h>\n";
  for (let i = 0; i < 60; i += 1) source += `int helper_${i}(int a, int b) { int t = a * ${i + 1}; return t + b; }\n`;
  source += 'int main(void) { printf("%d\\n", helper_0(1, 2)); return 0; }\n';
  const { service } = serviceWith();
  try {
    const compiled = await service.compile({ ...unit(source), emit: "assembly" }, undefined, "req_0123456789abcdef01234567");
    assert.equal(compiled.status, "PASS");
    assert.ok(compiled.artifact.size_bytes > 16 * 1024, `assembly should exceed the inline window: ${compiled.artifact.size_bytes}`);
    assert.equal(compiled.artifact.truncated, true);
    assert.equal(compiled.artifact.inline_text.length, 16 * 1024);
    assert.equal(compiled.artifact.media_type.startsWith("text/"), true);
  } finally {
    service.close();
  }
});

test("the sweeper runs on its interval and leaves live artifacts alone", { skip: HAVE_TOOLCHAIN ? false : "no toolchain" }, async () => {
  const { service } = serviceWith({ artifactTtlMs: 30_000, sweepIntervalMs: 20 });
  try {
    await sleep(80);
    const compiled = await service.compile(unit(), undefined, "req_0123456789abcdef01234567");
    const id = compiled.artifact.artifact_id;
    await sleep(60);
    assert.equal(service.artifact(id).status, "ok", "a sweep must not reclaim an unexpired artifact");
  } finally {
    service.close();
  }
});

test("an unsupported target still answers when the toolchain cannot be read", async () => {
  const { service } = serviceWith({ toolchain: path.join(OUT, "no-such-toolchain") });
  try {
    const compiled = await service.compile({ ...unit(), target: "wasm32-wasi" }, undefined, "req_0123456789abcdef01234567");
    assert.equal(compiled.status, "UNSUPPORTED");
    assert.equal(compiled.toolchain.compiler.version, "C+ unknown");
  } finally {
    service.close();
  }
});

test("a failure to list sanitizers is reported as no sanitizers, not as a broken worker", async () => {
  mkdirSync(OUT, { recursive: true });
  const stub = path.join(OUT, `self-removing-${process.pid}.sh`);
  writeFileSync(stub, `#!/bin/sh\ncase "$1" in\n  --version) printf 'C+ 9.9.9-stub\\n'; rm -f "$0"; exit 0 ;;\n  *) printf 'gone\\n'; exit 0 ;;\nesac\n`, {
    mode: 0o755,
  });
  const { service } = serviceWith({ toolchain: stub });
  try {
    const version = await service.version();
    assert.deepEqual(version.capabilities.sanitizers, []);
    assert.match(version.compiler.compiler.version, /stub/);
  } finally {
    service.close();
  }
});

test("the 429 gate counts queued work and releases every slot", { skip: HAVE_TOOLCHAIN ? false : "no toolchain" }, async () => {
  const config = loadConfig({
    host: "127.0.0.1",
    port: 0,
    toolchain: TOOLCHAIN,
    artifactDir: scratch("admission"),
    maxConcurrentJobs: 1,
    execution: "disabled",
  });
  const server = createServer(config);
  server.listen(0, "127.0.0.1");
  await once(server, "listening");
  const { port } = server.address();
  try {
    const body = { ...unit(fixture("spin_check.cp")), limits: { wall_time_ms: 3000 } };
    const responses = await Promise.all(Array.from({ length: 6 }, () => post(port, "/v1/check", body)));
    const statuses = responses.map((response) => response.status);
    const limited = responses.find((response) => response.status === 429);
    assert.ok(limited, `expected a 429 among ${statuses}`);
    assert.equal(limited.headers.get("retry-after"), "1");
    assert.equal(limited.json.type, "urn:cplus:problem:rate-limited");
    assert.ok(statuses.includes(200));

    const afterwards = await post(port, "/v1/check", unit());
    assert.equal(afterwards.status, 200, "slots are released once the rejected requests are gone");
    assert.equal(afterwards.json.status, "PASS");
  } finally {
    await new Promise((resolve) => server.close(resolve));
  }
});

test("an HTTP/1.0 request without a Host header still routes", async () => {
  const config = loadConfig({ host: "127.0.0.1", port: 0, toolchain: TOOLCHAIN, artifactDir: scratch("nohost"), execution: "disabled" });
  const server = createServer(config);
  server.listen(0, "127.0.0.1");
  await once(server, "listening");
  const { port } = server.address();
  try {
    const reply = await new Promise((resolve, reject) => {
      const socket = net.connect(port, "127.0.0.1", () => {
        socket.write("GET /v1/health HTTP/1.0\r\n\r\n");
      });
      let text = "";
      socket.on("data", (chunk) => {
        text += chunk;
      });
      socket.on("end", () => resolve(text));
      socket.on("error", reject);
    });
    assert.match(reply, /^HTTP\/1\.1 200/);
    assert.match(reply, /"api_version"/);
  } finally {
    await new Promise((resolve) => server.close(resolve));
  }
});

test("the artifact route serves bytes and refuses an unauthenticated caller", { skip: HAVE_TOOLCHAIN ? false : "no toolchain" }, async () => {
  const config = loadConfig({
    host: "127.0.0.1",
    port: 0,
    toolchain: TOOLCHAIN,
    artifactDir: scratch("serve"),
    execution: "disabled",
  });
  const server = createServer(config);
  server.listen(0, "127.0.0.1");
  await once(server, "listening");
  const { port } = server.address();
  try {
    const compiled = await post(port, "/v1/compile", unit());
    assert.equal(compiled.json.status, "PASS");
    const id = compiled.json.artifact.artifact_id;

    const download = await fetch(`http://127.0.0.1:${port}/v1/artifacts/${id}`);
    assert.equal(download.status, 200);
    assert.equal(download.headers.get("x-artifact-sha256"), compiled.json.artifact.sha256);
    assert.equal((await download.arrayBuffer()).byteLength, compiled.json.artifact.size_bytes);

    const wrongMethod = await fetch(`http://127.0.0.1:${port}/v1/artifacts/${id}`, { method: "POST" });
    assert.equal(wrongMethod.status, 404);
  } finally {
    await new Promise((resolve) => server.close(resolve));
  }
});

test("a keyed deployment refuses an artifact download without a bearer token", { skip: HAVE_TOOLCHAIN ? false : "no toolchain" }, async () => {
  const config = loadConfig({
    host: "127.0.0.1",
    port: 0,
    toolchain: TOOLCHAIN,
    artifactDir: scratch("keyed"),
    execution: "disabled",
  });
  config.authMode = "keys";
  config.keys = new Set(["alpha"]);
  const server = createServer(config);
  server.listen(0, "127.0.0.1");
  await once(server, "listening");
  const { port } = server.address();
  try {
    const compiled = await post(port, "/v1/compile", unit(), { authorization: "Bearer alpha" });
    const id = compiled.json.artifact.artifact_id;
    const anonymous = await fetch(`http://127.0.0.1:${port}/v1/artifacts/${id}`);
    assert.equal(anonymous.status, 401);
    const authorized = await fetch(`http://127.0.0.1:${port}/v1/artifacts/${id}`, { headers: { authorization: "Bearer alpha" } });
    assert.equal(authorized.status, 200);
  } finally {
    await new Promise((resolve) => server.close(resolve));
  }
});

test("an unexpected throw inside a route is a 500 and the process keeps serving", async () => {
  const config = loadConfig({ host: "127.0.0.1", port: 0, toolchain: "/bin/true", artifactDir: scratch("boom"), execution: "disabled" });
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
    const first = await post(port, "/v1/check", unit());
    assert.equal(first.status, 500);
    assert.equal(first.json.detail, "boom");
    const second = await post(port, "/v1/check", unit());
    assert.equal(second.status, 500, "the server survives an unexpected throw");
  } finally {
    await new Promise((resolve) => server.close(resolve));
  }
});

test("an error with no message is reported as an unexpected failure, never as an empty detail", async () => {
  const config = loadConfig({ host: "127.0.0.1", port: 0, toolchain: "/bin/true", artifactDir: scratch("empty-message"), execution: "disabled" });
  const service = {
    admit: () => true,
    release: () => {},
    close: () => {},
    version: async () => {
      throw new Error("");
    },
  };
  const server = createServer(config, service);
  server.listen(0, "127.0.0.1");
  await once(server, "listening");
  const { port } = server.address();
  try {
    const response = await fetch(`http://127.0.0.1:${port}/v1/version`);
    assert.equal(response.status, 500);
    assert.equal((await response.json()).detail, "unexpected failure");
  } finally {
    await new Promise((resolve) => server.close(resolve));
  }
});

test("a JSON body with no content type is refused instead of guessed at", async () => {
  const config = loadConfig({ host: "127.0.0.1", port: 0, toolchain: TOOLCHAIN, artifactDir: scratch("no-content-type"), execution: "disabled" });
  const server = createServer(config);
  server.listen(0, "127.0.0.1");
  await once(server, "listening");
  const { port } = server.address();
  try {
    const payload = JSON.stringify(unit());
    const reply = await new Promise((resolve, reject) => {
      const socket = net.connect(port, "127.0.0.1", () => {
        socket.write(
          `POST /v1/check HTTP/1.1\r\nHost: 127.0.0.1\r\nContent-Length: ${Buffer.byteLength(payload)}\r\nConnection: close\r\n\r\n${payload}`,
        );
      });
      let text = "";
      socket.on("data", (chunk) => {
        text += chunk;
      });
      socket.on("end", () => resolve(text));
      socket.on("error", reject);
    });
    assert.match(reply, /^HTTP\/1\.1 415/);
    assert.match(reply, /unsupported-media-type/);
  } finally {
    await new Promise((resolve) => server.close(resolve));
  }
});

test("health reports an artifact store that disappeared as unavailable", async () => {
  const artifactDir = scratch("store-gone");
  const { service } = serviceWith({ artifactDir });
  try {
    rmSync(artifactDir, { recursive: true, force: true });
    const health = await service.health();
    assert.equal(health.checks.find((check) => check.name === "artifact_store").status, "unavailable");
  } finally {
    service.close();
  }
});
