import assert from "node:assert/strict";
import { execFileSync, spawn } from "node:child_process";
import { existsSync, readFileSync } from "node:fs";
import path from "node:path";
import { after, before, describe, test } from "node:test";
import { fileURLToPath } from "node:url";

const here = path.dirname(fileURLToPath(import.meta.url));
const SERVICE_DIR = path.resolve(here, "..");
const REPO_ROOT = path.resolve(SERVICE_DIR, "../..");
const SERVICE_BIN = path.join(SERVICE_DIR, "bin", "cplus-api.js");
const TOOLCHAIN = process.env.CPLUS_API_TOOLCHAIN ?? path.join(REPO_ROOT, "build", "c+");
const HAVE_TOOLCHAIN = existsSync(TOOLCHAIN);

function fixture(name) {
  return readFileSync(path.join(here, "fixtures", name), "utf8");
}

const sleep = (ms) => new Promise((resolve) => setTimeout(resolve, ms));

function unit(content, filename = "main.cp") {
  return { source: { content, filename } };
}

async function startServer() {
  const child = spawn(process.execPath, [SERVICE_BIN, "--port", "0", "--toolchain", TOOLCHAIN], {
    cwd: SERVICE_DIR,
    env: { ...process.env, CPLUS_API_KEYS: "" },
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

async function post(base, pathname, body) {
  const response = await fetch(base + pathname, {
    method: "POST",
    headers: { "content-type": "application/json" },
    body: JSON.stringify(body),
  });
  return { status: response.status, json: await response.json() };
}

function processesMatching(marker) {
  const out = execFileSync("/bin/ps", ["-A", "-o", "command="], { encoding: "utf8" });
  return out.split("\n").filter((line) => line.includes(marker));
}

async function noSurvivors(marker) {
  for (let attempt = 0; attempt < 20; attempt += 1) {
    if (processesMatching(marker).length === 0) return [];
    await sleep(100);
  }
  return processesMatching(marker);
}
describe("resource limits stop the program", { skip: HAVE_TOOLCHAIN ? false : `no toolchain at ${TOOLCHAIN}` }, () => {
  let server;

  before(async () => {
    server = await startServer();
  });

  after(async () => {
    await server.stop();
  });

  test("an allocation loop is stopped by the resident-memory budget, not the wall clock", async () => {
    const response = await post(server.base, "/v1/run", {
      ...unit(fixture("hog.c"), "hog.c"),
      options: { mode: "legacy_c" },
      limits: { memory_mb: 16, wall_time_ms: 10_000, output_bytes: 1024 },
    });
    const execution = response.json.execution;
    assert.equal(response.json.compile.status, "PASS");
    assert.equal(execution.status, "RESOURCE_EXCEEDED", `got ${execution.status}: ${JSON.stringify(execution)}`);
    assert.equal(execution.limit_kind, "memory");
    assert.equal(execution.exit_code, null, "a stop the supervisor caused is not the program's own exit");
    assert.equal(execution.timed_out_at_ms, null, "a memory stop must not be reported as a wall-clock timeout");
    assert.ok(execution.wall_time_ms < 5000, `the run must not have reached the wall budget: ${execution.wall_time_ms}ms`);
    assert.ok(execution.peak_memory_kb >= 16 * 1024, `the peak must include the overrun: ${execution.peak_memory_kb}kB`);
    assert.equal(response.json.limits_applied.memory_mb, 16);
  });

  test("a fork bomb is stopped by the process-count budget and leaves no survivors", async () => {
    const marker = `cplus-forkbomb-${process.pid}-${Date.now()}`;
    const response = await post(server.base, "/v1/run", {
      ...unit(fixture("forkbomb.c"), "forkbomb.c"),
      options: { mode: "legacy_c" },
      args: [marker],
      limits: { process_count: 4, wall_time_ms: 10_000, memory_mb: 256, output_bytes: 1024 },
    });
    const execution = response.json.execution;
    assert.equal(response.json.compile.status, "PASS");
    assert.equal(execution.status, "RESOURCE_EXCEEDED", `got ${execution.status}: ${JSON.stringify(execution)}`);
    assert.equal(execution.limit_kind, "process_count");
    assert.equal(execution.timed_out_at_ms, null);
    const survivors = await noSurvivors(marker);
    assert.deepEqual(survivors, [], "the process group must be gone when the response returns");
  });

  test("an infinite CPU loop is stopped by the default CPU budget", async () => {
    const response = await post(server.base, "/v1/run", { ...unit(fixture("burn.cp")), options: { mode: "safe" } });
    const execution = response.json.execution;
    assert.equal(response.json.compile.status, "PASS");
    assert.equal(execution.status, "RESOURCE_EXCEEDED", `got ${execution.status}: ${JSON.stringify(execution)}`);
    assert.equal(execution.limit_kind, "cpu_time");
    assert.equal(response.json.limits_applied.cpu_time_ms, 2000, "the default CPU budget is what stopped it");
    assert.equal(execution.timed_out_at_ms, null);
  });

  test("a program that respects its budget is not killed by any of them", async () => {
    const response = await post(server.base, "/v1/run", { ...unit(fixture("ok.cp")), options: { mode: "safe" } });
    const execution = response.json.execution;
    assert.equal(execution.status, "EXITED");
    assert.equal(execution.exit_code, 0);
    assert.equal(execution.limit_kind, null);
    // A program that finishes inside the first sampling interval has nothing to
    // report: `peak_memory_kb` is the peak the supervisor measured, not an
    // estimate, and `limits.test.mjs` pins the measured case with a longer run.
    assert.ok(
      execution.peak_memory_kb === null || execution.peak_memory_kb > 0,
      `a reported peak must be a measurement, got ${execution.peak_memory_kb}`,
    );
    assert.deepEqual(response.json.limits_applied, {
      wall_time_ms: 4000,
      cpu_time_ms: 2000,
      memory_mb: 256,
      process_count: 32,
      output_bytes: 65536,
      clamped: false,
    });
  });

  test("a process-count budget outside the documented range is a 422 that names the field", async () => {
    for (const value of [0, 65]) {
      const response = await post(server.base, "/v1/check", {
        ...unit(fixture("ok.cp")),
        options: { mode: "safe" },
        limits: { process_count: value },
      });
      assert.equal(response.status, 422, `process_count ${value} must be rejected`);
      assert.ok(
        response.json.errors.some((error) => error.location === "/limits/process_count"),
        JSON.stringify(response.json.errors),
      );
    }
    const accepted = await post(server.base, "/v1/check", {
      ...unit(fixture("ok.cp")),
      options: { mode: "safe" },
      limits: { process_count: 64 },
    });
    assert.equal(accepted.status, 200);
  });
});

