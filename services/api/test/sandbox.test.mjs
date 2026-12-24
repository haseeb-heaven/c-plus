import assert from "node:assert/strict";
import { chmodSync, existsSync, mkdtempSync, rmSync, writeFileSync } from "node:fs";
import os from "node:os";
import path from "node:path";
import { test } from "node:test";
import { fileURLToPath } from "node:url";
import { loadConfig, REPO_ROOT } from "../src/config.js";
import { executeProgram, sandboxReport, isolationFor } from "../src/executor.js";
import { clearSandboxCache, detectSandbox } from "../src/sandbox.js";
import { createService } from "../src/service.js";

const here = path.dirname(fileURLToPath(import.meta.url));
const TOOLCHAIN = process.env.CPLUS_API_TOOLCHAIN ?? path.join(REPO_ROOT, "build", "c+");
const HAVE_TOOLCHAIN = existsSync(TOOLCHAIN);

function scratch(name) {
  return mkdtempSync(path.join(os.tmpdir(), `cplus-${name}-`));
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

test("sandbox availability comes from the helper probe and the host platform", () => {
  const dir = scratch("probe");
  try {
    const helper = path.join(dir, "helper");
    writeFileSync(helper, "#!/bin/sh\nexit 0\n", { mode: 0o755 });
    chmodSync(helper, 0o755);
    clearSandboxCache();
    clearSandboxCache();
    const mac = detectSandbox({ platform: "darwin", helper, probe: () => ({ available: true, reason: null }) });
    assert.equal(mac.available, false);
    assert.match(mac.reason, /no Linux sandbox/);

    const missing = detectSandbox({ platform: "linux", helper: path.join(dir, "missing"), probe: () => ({ available: true, reason: null }) });
    assert.equal(missing.available, false);
    assert.match(missing.reason, /missing or not executable/);

    clearSandboxCache();
    const refused = detectSandbox({ platform: "linux", helper, probe: () => ({ available: false, reason: "unshare(CLONE_NEWUSER): Operation not permitted" }) });
    assert.equal(refused.available, false);
    assert.match(refused.reason, /Operation not permitted/);

    clearSandboxCache();
    const accepted = detectSandbox({ platform: "linux", helper, probe: () => ({ available: true, reason: null }) });
    assert.equal(accepted.available, true);
    assert.equal(accepted.helperPath, helper);
  } finally {
    clearSandboxCache();
    rmSync(dir, { recursive: true, force: true });
  }
});

test("execution policy never calls the unsandboxed child process sandboxed", () => {
  withEnv({ CPLUS_API_KEYS: undefined, CPLUS_API_EXECUTION: undefined, CPLUS_API_HOST: undefined }, () => {
    const unavailable = { available: false, helperPath: "/missing", reason: "no sandbox" };
    const local = loadConfig({ host: "127.0.0.1", port: 0, sandbox: unavailable });
    assert.equal(local.executionMode, "local");
    assert.equal(local.executionEnabled, true);
    assert.equal(local.executionSandboxed, false);
    assert.equal(isolationFor(local.executionSandboxed), "process_group_rlimits");

    const available = { available: true, helperPath: "/bin/true", reason: null };
    const sandboxed = loadConfig({ host: "127.0.0.1", port: 0, sandbox: available });
    assert.equal(sandboxed.executionMode, "sandboxed");
    assert.equal(sandboxed.executionSandboxed, true);
    assert.equal(isolationFor(sandboxed.executionSandboxed), "linux_userns_mountns_netns_seccomp_rlimits");

    assert.throws(
      () => loadConfig({ host: "127.0.0.1", port: 0, execution: "sandboxed", sandbox: unavailable }),
      /sandbox is unavailable/,
    );
    assert.throws(
      () => loadConfig({ host: "0.0.0.0", port: 0, keys: new Set(["k"]), sandbox: available, execution: "local" }),
      /localhost|loopback|no CPLUS_API_KEYS/,
    );
  });
});

test("a public bind refuses the unsandboxed mode and requires an available sandbox", () => {
  withEnv({ CPLUS_API_KEYS: "alpha", CPLUS_API_EXECUTION: undefined, CPLUS_API_HOST: undefined }, () => {
    assert.throws(
      () => loadConfig({ host: "0.0.0.0", port: 0, sandbox: { available: false, helperPath: "/missing", reason: "no sandbox" } }),
      /explicit CPLUS_API_EXECUTION/,
    );
    assert.throws(
      () =>
        loadConfig({
          host: "0.0.0.0",
          port: 0,
          execution: "local",
          sandbox: { available: true, helperPath: "/bin/true", reason: null },
        }),
      /unsandboxed and is allowed only on a loopback bind/,
    );
    assert.throws(
      () =>
        loadConfig({
          host: "0.0.0.0",
          port: 0,
          execution: "sandboxed",
          sandbox: { available: false, helperPath: "/missing", reason: "no sandbox" },
        }),
      /sandbox is unavailable/,
    );
    const accepted = loadConfig({
      host: "0.0.0.0",
      port: 0,
      execution: "sandboxed",
      sandbox: { available: true, helperPath: "/bin/true", reason: null },
    });
    assert.equal(accepted.executionMode, "sandboxed");
  });
});

test("the sandbox report denies network and filesystem only for a sandboxed run", () => {
  const sandboxed = sandboxReport({ sandboxed: true });
  assert.equal(sandboxed.network, "denied");
  assert.equal(sandboxed.filesystem, "private_workspace");
  assert.deepEqual(sandboxed.namespaces, ["user", "mount", "net", "pid", "ipc", "uts"]);
  assert.equal(sandboxed.seccomp, "deny_list");
  assert.equal(sandboxed.identity, "unprivileged_uid_65534");
  assert.equal(sandboxed.runtime_libraries, "read_only");
  const local = sandboxReport();
  assert.equal(local.network, "enabled");
  assert.equal(local.filesystem, "not_isolated");
  assert.equal(local.namespaces, undefined);
});

test("a sandbox helper setup failure fails closed instead of running the program", async () => {
  const dir = scratch("failclosed");
  const helper = path.join(dir, "helper");
  writeFileSync(helper, '#!/bin/sh\necho "cplus-sandbox: fake setup failure" >&3\nexit 125\n', { mode: 0o755 });
  chmodSync(helper, 0o755);
  try {
    const run = await executeProgram({
      programPath: path.join(dir, "program"),
      cwd: dir,
      argv: [],
      stdin: null,
      timeoutMs: 2000,
      cpuTimeMs: 1000,
      memoryMb: 64,
      processCount: 4,
      sanitized: false,
      outputBytes: 4096,
      sampleIntervalMs: 10,
      sandboxed: true,
      sandboxHelper: helper,
    });
    assert.equal(run.status, "NOT_RUN");
    assert.equal(run.reason, "sandbox_setup_failed");
    assert.equal(run.exit_code, null);
    assert.match(run.setupError ?? "", /fake setup failure/);
  } finally {
    rmSync(dir, { recursive: true, force: true });
  }
});

test("a sandboxed deployment reports bounded_child_process when no sandbox exists", { skip: HAVE_TOOLCHAIN ? false : "no toolchain" }, async () => {
  const dir = scratch("local-service");
  try {
    const config = loadConfig({
      host: "127.0.0.1",
      port: 0,
      toolchain: TOOLCHAIN,
      artifactDir: dir,
      execution: "local",
      sandbox: { available: false, helperPath: "/missing", reason: "no sandbox" },
    });
    const service = createService(config);
    try {
      const version = await service.version();
      assert.equal(version.capabilities.execution.native, "bounded_child_process");
      assert.equal(version.capabilities.execution.isolation, "process_group_rlimits");
      const health = await service.health();
      assert.equal(health.checks.find((check) => check.name === "execution_sandbox").status, "degraded");
    } finally {
      service.close();
    }
  } finally {
    rmSync(dir, { recursive: true, force: true });
  }
});
