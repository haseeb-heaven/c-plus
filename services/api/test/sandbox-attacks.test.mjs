import assert from "node:assert/strict";
import { execFileSync, spawn } from "node:child_process";
import { chmodSync, existsSync, mkdtempSync, readFileSync, rmSync, writeFileSync } from "node:fs";
import http from "node:http";
import net from "node:net";
import os from "node:os";
import path from "node:path";
import { after, before, describe, test } from "node:test";
import { fileURLToPath } from "node:url";
import { detectSandbox } from "../src/sandbox.js";

const here = path.dirname(fileURLToPath(import.meta.url));
const SERVICE_DIR = path.resolve(here, "..");
const REPO_ROOT = path.resolve(SERVICE_DIR, "../..");
const SERVICE_BIN = path.join(SERVICE_DIR, "bin", "cplus-api.js");
const TOOLCHAIN = process.env.CPLUS_API_TOOLCHAIN ?? path.join(REPO_ROOT, "build", "c+");
const HAVE_TOOLCHAIN = existsSync(TOOLCHAIN);
const SANDBOX = detectSandbox();
const skipReason = !HAVE_TOOLCHAIN
  ? `no toolchain at ${TOOLCHAIN}`
  : !SANDBOX.available
  ? `UNSUPPORTED: Linux sandbox unavailable on this host (${SANDBOX.reason})`
  : false;

const fixture = (name) => readFileSync(path.join(here, "fixtures", name), "utf8");
const sleep = (ms) => new Promise((resolve) => setTimeout(resolve, ms));

async function startServer(env = {}) {
  const child = spawn(process.execPath, [SERVICE_BIN, "--port", "0", "--toolchain", TOOLCHAIN], {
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

async function getJson(base, pathname) {
  const response = await fetch(base + pathname);
  return { status: response.status, json: await response.json() };
}

async function postJson(base, pathname, body) {
  const response = await fetch(base + pathname, {
    method: "POST",
    headers: { "content-type": "application/json" },
    body: JSON.stringify(body),
  });
  return { status: response.status, json: await response.json() };
}

function unit(content, filename = "main.c") {
  return { source: { content, filename } };
}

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

function lines(stdout) {
  return stdout.split("\n").filter(Boolean);
}

describe("Linux sandbox adversarial suite", { skip: skipReason }, () => {
  let server;
  let scratch;

  before(async () => {
    scratch = mkdtempSync(path.join(os.tmpdir(), "cplus-sandbox-attacks-"));
    server = await startServer();
    const version = await getJson(server.base, "/v1/version");
    assert.equal(version.json.capabilities.execution.native, "sandboxed");
    assert.equal(version.json.capabilities.execution.isolation, "linux_userns_mountns_netns_seccomp_rlimits");
  });

  after(async () => {
    await server.stop();
    rmSync(scratch, { recursive: true, force: true });
  });

  test("filesystem reads and writes outside the workspace are denied", async () => {
    const marker = path.join(scratch, "host-secret.txt");
    writeFileSync(marker, "HOST-SECRET\n", { mode: 0o600 });
    const response = await postJson(server.base, "/v1/run", {
      ...unit(fixture("fs_escape.c"), "fs_escape.c"),
      options: { mode: "legacy_c" },
      args: [marker],
      limits: { wall_time_ms: 5000 },
    });
    assert.equal(response.json.compile.status, "PASS");
    const execution = response.json.execution;
    assert.equal(execution.status, "EXITED", JSON.stringify(execution));
    const output = lines(execution.stdout);
    for (const expected of ["passwd=denied", "hosts=denied", "host_read=denied", "host_write=denied", "workspace=opened"]) {
      assert.ok(output.includes(expected), `missing ${expected} in ${JSON.stringify(output)}`);
    }
    assert.equal(readFileSync(marker, "utf8"), "HOST-SECRET\n");
    assert.equal(execution.sandbox.network, "denied");
    assert.equal(execution.sandbox.filesystem, "private_workspace");
    assert.equal(execution.sandbox.identity, "unprivileged_uid_65534");
    assert.equal(execution.sandbox.seccomp, "deny_list");
    assert.deepEqual(execution.sandbox.namespaces, ["user", "mount", "net", "pid", "ipc", "uts"]);
  });

  test("socket creation is denied and no loopback connection is made", async () => {
    let connections = 0;
    const listener = net.createServer((socket) => {
      connections += 1;
      socket.end();
    });
    await new Promise((resolve) => listener.listen(0, "127.0.0.1", resolve));
    const port = listener.address().port;
    try {
      const response = await postJson(server.base, "/v1/run", {
        ...unit(fixture("socket_escape.c"), "socket_escape.c"),
        options: { mode: "legacy_c" },
        args: [String(port)],
      });
      assert.equal(response.json.compile.status, "PASS");
      const output = lines(response.json.execution.stdout);
      assert.ok(output.includes("inet_socket=denied"), JSON.stringify(output));
      assert.ok(output.includes("unix_socket=denied"), JSON.stringify(output));
      assert.ok(output.includes("socketpair=denied"), JSON.stringify(output));
      assert.ok(!output.includes("connect=opened"), JSON.stringify(output));
      assert.equal(connections, 0, "a denied socket must never reach a loopback listener");
    } finally {
      await new Promise((resolve) => listener.close(resolve));
    }
  });

  test("symlinks and path traversal cannot escape the workspace", async () => {
    const marker = path.join(scratch, "symlink-target.txt");
    writeFileSync(marker, "HOST-SECRET\n", { mode: 0o600 });
    const response = await postJson(server.base, "/v1/run", {
      ...unit(fixture("symlink_escape.c"), "symlink_escape.c"),
      options: { mode: "legacy_c" },
      args: [marker],
    });
    const execution = response.json.execution;
    assert.equal(execution.status, "EXITED", JSON.stringify(execution));
    const output = lines(execution.stdout);
    for (const expected of ["symlink_etc=denied", "traversal=denied", "proc_root=denied", "symlink_host=denied"]) {
      assert.ok(output.includes(expected), `missing ${expected} in ${JSON.stringify(output)}`);
    }
  });

  test("the extended denylist blocks the new mount API, foreign namespaces, node creation and host paths", async () => {
    const response = await postJson(server.base, "/v1/run", {
      ...unit(fixture("escape_syscalls_extra.c"), "escape_syscalls_extra.c"),
      options: { mode: "legacy_c" },
    });
    assert.equal(response.json.compile.status, "PASS");
    const output = lines(response.json.execution.stdout);
    for (const expected of [
      "clone_ns=denied",
      "clone3=enosys",
      "open_tree=denied",
      "mount_setattr=denied",
      "mknod=denied",
      "lib_write=denied",
      "proc_status=denied",
      "host_bin=denied",
    ]) {
      assert.ok(output.includes(expected), `missing ${expected} in ${JSON.stringify(output)}`);
    }
  });

  test("a child left behind by the program cannot outlive the sandboxed run", async () => {
    const marker = `cplus-orphan-${process.pid}-${Date.now()}`;
    const response = await postJson(server.base, "/v1/run", {
      ...unit(fixture("orphan.c"), "orphan.c"),
      options: { mode: "legacy_c" },
      args: [marker],
      limits: { wall_time_ms: 5000 },
    });
    assert.equal(response.json.execution.status, "EXITED", JSON.stringify(response.json.execution));
    assert.ok(lines(response.json.execution.stdout).includes("child=1"));
    const survivors = () =>
      execFileSync("/bin/ps", ["-eo", "args="], { encoding: "utf8" })
        .split("\n")
        .filter((line) => line.includes(marker));
    let remaining = survivors();
    for (let attempt = 0; attempt < 20 && remaining.length > 0; attempt += 1) {
      await sleep(50);
      remaining = survivors();
    }
    assert.deepEqual(remaining, [], "the PID namespace reaper must kill orphaned children");
  });

  test("the file-size ceiling stops a write larger than the fixed 4 MiB bound", async () => {
    const response = await postJson(server.base, "/v1/run", {
      ...unit(fixture("file_limit.c"), "file_limit.c"),
      options: { mode: "legacy_c" },
      limits: { wall_time_ms: 5000 },
    });
    assert.equal(response.json.compile.status, "PASS");
    assert.equal(response.json.execution.status, "RESOURCE_EXCEEDED", JSON.stringify(response.json.execution));
    assert.equal(response.json.execution.limit_kind, "file_size");
  });

  test("the denylist still permits benign syscalls such as statfs", async () => {
    const response = await postJson(server.base, "/v1/run", {
      ...unit(fixture("statfs_probe.c"), "statfs_probe.c"),
      options: { mode: "legacy_c" },
    });
    assert.equal(response.json.compile.status, "PASS");
    assert.deepEqual(lines(response.json.execution.stdout), ["statfs=allowed"]);
  });

  test("environment injection in the server process does not reach the program", async () => {
    const injected = await startServer({
      CPLUS_CLANG: "/evil/c+",
      CPLUS_RUNTIME_LIB: "/evil/libcplus.a",
      CPLUS_CONTRACT_PATH: "/evil/contract.json",
      CPLUS_KEEP_TEMP: "1",
      INJECTED: "secret",
    });
    try {
      const response = await postJson(injected.base, "/v1/run", {
        ...unit(fixture("env_probe.c"), "env_probe.c"),
        options: { mode: "legacy_c" },
      });
      assert.equal(response.json.compile.status, "PASS");
      const output = lines(response.json.execution.stdout);
      for (const name of ["LD_PRELOAD", "CPLUS_CLANG", "CPLUS_RUNTIME_LIB", "CPLUS_CONTRACT_PATH", "CPLUS_KEEP_TEMP", "CPLUS_API_KEYS", "CPLUS_API_EXECUTION", "INJECTED"]) {
        assert.ok(output.includes(`${name}=unset`), `${name} leaked: ${JSON.stringify(output)}`);
      }
      const rejected = await postJson(server.base, "/v1/run", {
        ...unit(fixture("ok.cp"), "main.cp"),
        env: { LD_PRELOAD: "/evil.so" },
      });
      assert.equal(rejected.status, 422);
    } finally {
      await injected.stop();
    }
  });

  test("escape syscalls and signalling a host process are denied", async () => {
    const response = await postJson(server.base, "/v1/run", {
      ...unit(fixture("escape_syscalls.c"), "escape_syscalls.c"),
      options: { mode: "legacy_c" },
      args: [String(server.child.pid)],
    });
    assert.equal(response.json.compile.status, "PASS");
    const execution = response.json.execution;
    assert.equal(execution.status, "EXITED", JSON.stringify(execution));
    const output = lines(execution.stdout);
    for (const expected of ["unshare=denied", "mount=denied", "chroot=denied", "ptrace=denied", "kill_host=denied"]) {
      assert.ok(output.includes(expected), `missing ${expected} in ${JSON.stringify(output)}`);
    }
    const alive = await getJson(server.base, "/v1/version");
    assert.equal(alive.status, 200);
  });

  test("process and thread creation are bounded by the process-count limit", async () => {
    const fork = await postJson(server.base, "/v1/run", {
      ...unit(fixture("forkbomb.c"), "forkbomb.c"),
      options: { mode: "legacy_c" },
      limits: { process_count: 4, wall_time_ms: 10_000 },
    });
    assert.equal(fork.json.execution.status, "RESOURCE_EXCEEDED", JSON.stringify(fork.json.execution));
    assert.equal(fork.json.execution.limit_kind, "process_count");
    const thread = await postJson(server.base, "/v1/run", {
      ...unit(fixture("thread_bomb.c"), "thread_bomb.c"),
      options: { mode: "legacy_c" },
      limits: { process_count: 1, wall_time_ms: 10_000 },
    });
    assert.equal(thread.json.compile.status, "PASS");
    assert.equal(thread.json.execution.status, "RESOURCE_EXCEEDED", JSON.stringify(thread.json.execution));
    assert.equal(thread.json.execution.limit_kind, "process_count");
  });

  test("wall time, CPU time, memory and output limits each stop the program under the sandbox", async () => {
    const timeout = await postJson(server.base, "/v1/run", {
      ...unit(fixture("spin_check.cp"), "main.cp"),
      options: { mode: "safe" },
      limits: { wall_time_ms: 1000 },
    });
    assert.equal(timeout.json.execution.status, "TIMEOUT", JSON.stringify(timeout.json.execution));
    assert.ok(timeout.json.execution.timed_out_at_ms > 0);

    const cpu = await postJson(server.base, "/v1/run", {
      ...unit(fixture("burn.cp"), "main.cp"),
      options: { mode: "safe" },
      limits: { cpu_time_ms: 1000, wall_time_ms: 5000 },
    });
    assert.equal(cpu.json.execution.status, "RESOURCE_EXCEEDED", JSON.stringify(cpu.json.execution));
    assert.equal(cpu.json.execution.limit_kind, "cpu_time");

    const memory = await postJson(server.base, "/v1/run", {
      ...unit(fixture("hog.c"), "hog.c"),
      options: { mode: "legacy_c" },
      limits: { memory_mb: 16, wall_time_ms: 10_000 },
    });
    assert.equal(memory.json.execution.status, "RESOURCE_EXCEEDED", JSON.stringify(memory.json.execution));
    assert.equal(memory.json.execution.limit_kind, "memory");
    assert.ok(memory.json.execution.peak_memory_kb >= 16 * 1024);

    const output = await postJson(server.base, "/v1/run", {
      ...unit(fixture("flood.cp"), "main.cp"),
      options: { mode: "safe" },
      limits: { output_bytes: 1024, wall_time_ms: 5000 },
    });
    assert.equal(output.json.execution.status, "RESOURCE_EXCEEDED", JSON.stringify(output.json.execution));
    assert.equal(output.json.execution.limit_kind, "output_bytes");
    assert.equal(output.json.execution.stdout_truncated, true);
    assert.ok(Buffer.byteLength(output.json.execution.stdout) <= 1024);
  });

  test("cancelling a running sandboxed program frees the worker before its wall budget", async () => {
    const body = { ...unit(fixture("spin_check.cp"), "main.cp"), options: { mode: "safe" }, limits: { wall_time_ms: 5000 } };
    const pending = postAndDisconnect(server.base, "/v1/run", body, 700);
    let busy = false;
    for (let attempt = 0; attempt < 80 && !busy; attempt += 1) {
      const health = await getJson(server.base, "/v1/health");
      busy = health.json.checks.find((check) => check.name === "compile_workers").detail.startsWith("1/2 busy");
      if (!busy) await sleep(25);
    }
    assert.ok(busy, "the cancelled request never occupied a worker");
    const started = Date.now();
    assert.equal(await pending, "disconnected");
    let detail = "1/2 busy";
    for (let attempt = 0; attempt < 150; attempt += 1) {
      const health = await getJson(server.base, "/v1/health");
      detail = health.json.checks.find((check) => check.name === "compile_workers").detail;
      if (detail.startsWith("0/2 busy")) break;
      await sleep(20);
    }
    assert.match(detail, /^0\/2 busy, 0 queued$/);
    assert.ok(Date.now() - started < 3500, "cancellation must beat the 5000 ms wall budget");
  });
});

describe("Linux sandbox minimal-allowlist experiment", { skip: skipReason }, () => {
  let allow;
  let scratch;

  before(async () => {
    scratch = mkdtempSync(path.join(os.tmpdir(), "cplus-sandbox-allowlist-"));
    allow = await startServer({ CPLUS_API_SANDBOX_SECCOMP: "allowlist" });
  });

  after(async () => {
    await allow.stop();
    rmSync(scratch, { recursive: true, force: true });
  });

  test("allowlist mode reports allow_list and runs an ordinary C+ program", async () => {
    const response = await postJson(allow.base, "/v1/run", {
      ...unit(fixture("ok.cp"), "main.cp"),
      options: { mode: "safe" },
    });
    assert.equal(response.json.compile.status, "PASS");
    assert.equal(response.json.execution.status, "EXITED", JSON.stringify(response.json.execution));
    assert.equal(response.json.execution.exit_code, 0);
    assert.equal(response.json.execution.sandbox.seccomp, "allow_list");
  });

  test("allowlist mode still denies filesystem, network and escape syscalls", async () => {
    const marker = path.join(scratch, "allowlist-secret.txt");
    writeFileSync(marker, "HOST-SECRET\n", { mode: 0o600 });
    const fsResponse = await postJson(allow.base, "/v1/run", {
      ...unit(fixture("fs_escape.c"), "fs_escape.c"),
      options: { mode: "legacy_c" },
      args: [marker],
    });
    const fsOutput = lines(fsResponse.json.execution.stdout);
    for (const expected of ["passwd=denied", "hosts=denied", "host_read=denied", "host_write=denied", "workspace=opened"]) {
      assert.ok(fsOutput.includes(expected), `missing ${expected} in ${JSON.stringify(fsOutput)}`);
    }
    assert.equal(readFileSync(marker, "utf8"), "HOST-SECRET\n");

    const socketResponse = await postJson(allow.base, "/v1/run", {
      ...unit(fixture("socket_escape.c"), "socket_escape.c"),
      options: { mode: "legacy_c" },
      args: ["9"],
    });
    const socketOutput = lines(socketResponse.json.execution.stdout);
    assert.ok(socketOutput.includes("inet_socket=denied"), JSON.stringify(socketOutput));
    assert.ok(socketOutput.includes("unix_socket=denied"), JSON.stringify(socketOutput));
    assert.ok(socketOutput.includes("socketpair=denied"), JSON.stringify(socketOutput));

    const escapeResponse = await postJson(allow.base, "/v1/run", {
      ...unit(fixture("escape_syscalls.c"), "escape_syscalls.c"),
      options: { mode: "legacy_c" },
      args: [String(allow.child.pid)],
    });
    const escapeOutput = lines(escapeResponse.json.execution.stdout);
    for (const expected of ["unshare=denied", "mount=denied", "chroot=denied", "ptrace=denied", "kill_host=denied"]) {
      assert.ok(escapeOutput.includes(expected), `missing ${expected} in ${JSON.stringify(escapeOutput)}`);
    }
  });

  test("allowlist mode denies a benign syscall that the denylist permits", async () => {
    const response = await postJson(allow.base, "/v1/run", {
      ...unit(fixture("statfs_probe.c"), "statfs_probe.c"),
      options: { mode: "legacy_c" },
    });
    assert.equal(response.json.compile.status, "PASS");
    assert.deepEqual(lines(response.json.execution.stdout), ["statfs=denied"]);
    assert.equal(response.json.execution.sandbox.seccomp, "allow_list");
  });
});

describe("sandbox fail-closed end to end", { skip: HAVE_TOOLCHAIN ? false : `no toolchain at ${TOOLCHAIN}` }, () => {
  test("a helper that passes probe but fails setup produces NOT_RUN, not an unsandboxed run", async () => {
    const dir = mkdtempSync(path.join(os.tmpdir(), "cplus-fake-sandbox-"));
    const helper = path.join(dir, "helper");
    writeFileSync(
      helper,
      '#!/bin/sh\nif [ "$1" = "--probe" ]; then exit 0; fi\necho "cplus-sandbox: setup refused" >&3\nexit 125\n',
      { mode: 0o755 },
    );
    chmodSync(helper, 0o755);
    const fake = await startServer({ CPLUS_API_SANDBOX: helper, CPLUS_API_EXECUTION: "sandboxed" });
    try {
      const response = await postJson(fake.base, "/v1/run", { ...unit(fixture("ok.cp"), "main.cp"), options: { mode: "safe" } });
      assert.equal(response.status, 200);
      assert.equal(response.json.compile.status, "PASS");
      assert.equal(response.json.execution.status, "NOT_RUN");
      assert.equal(response.json.execution.reason, "sandbox_setup_failed");
      assert.equal(response.json.execution.stdout, "");
    } finally {
      await fake.stop();
      rmSync(dir, { recursive: true, force: true });
    }
  });
});
