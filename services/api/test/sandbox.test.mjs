import assert from "node:assert/strict";
import { spawnSync } from "node:child_process";
import { chmodSync, existsSync, mkdtempSync, rmSync, writeFileSync } from "node:fs";
import os from "node:os";
import path from "node:path";
import { test } from "node:test";
import { fileURLToPath } from "node:url";
import { loadConfig, REPO_ROOT } from "../src/config.js";
import { executeProgram, sandboxReport, isolationFor } from "../src/executor.js";
import { clearSandboxCache, detectSandbox, sandboxArgs } from "../src/sandbox.js";
import { createService } from "../src/service.js";

const here = path.dirname(fileURLToPath(import.meta.url));
const SERVICE_DIR = path.resolve(here, "..");
const SERVICE_BIN = path.join(SERVICE_DIR, "bin", "cplus-api.js");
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
  assert.equal(sandboxed.cgroup, "rlimit_fallback");
  assert.equal(sandboxed.identity, "unprivileged_uid_65534");
  assert.equal(sandboxed.runtime_libraries, "read_only");
  const allowlist = sandboxReport({ sandboxed: true, seccompMode: "allowlist", cgroupRoot: "/sys/fs/cgroup/cplus" });
  assert.equal(allowlist.seccomp, "allow_list");
  assert.equal(allowlist.cgroup, "v2_delegated");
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

test("a sandbox helper must complete the ready handshake before its run is trusted", async () => {
  const dir = scratch("handshake");
  const silent = path.join(dir, "silent-helper");
  writeFileSync(silent, "#!/bin/sh\nexit 125\n", { mode: 0o755 });
  chmodSync(silent, 0o755);
  const ready = path.join(dir, "ready-helper");
  writeFileSync(ready, '#!/bin/sh\necho "cplus-sandbox: ready" >&3\nexit 0\n', { mode: 0o755 });
  chmodSync(ready, 0o755);
  const base = {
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
  };
  try {
    const silentRun = await executeProgram({ ...base, sandboxHelper: silent });
    assert.equal(silentRun.status, "NOT_RUN");
    assert.equal(silentRun.reason, "sandbox_setup_failed");
    assert.match(silentRun.setupError ?? "", /ready handshake/);

    const readyRun = await executeProgram({ ...base, sandboxHelper: ready });
    assert.equal(readyRun.status, "EXITED");
    assert.equal(readyRun.exit_code, 0);
  } finally {
    rmSync(dir, { recursive: true, force: true });
  }
});

test("seccomp mode and delegated cgroup root come from the deployment environment", () => {
  const available = { available: true, helperPath: "/bin/true", reason: null };
  withEnv(
    { CPLUS_API_KEYS: undefined, CPLUS_API_EXECUTION: undefined, CPLUS_API_HOST: undefined, CPLUS_API_SANDBOX_SECCOMP: "allowlist", CPLUS_API_SANDBOX_CGROUP: "/sys/fs/cgroup/cplus" },
    () => {
      const config = loadConfig({ host: "127.0.0.1", port: 0, execution: "sandboxed", sandbox: available });
      assert.equal(config.sandboxSeccomp, "allowlist");
      assert.equal(config.sandboxCgroup, "/sys/fs/cgroup/cplus");
    },
  );
  withEnv({ CPLUS_API_SANDBOX_SECCOMP: "turbo" }, () => {
    assert.throws(
      () => loadConfig({ host: "127.0.0.1", port: 0, sandbox: available }),
      /CPLUS_API_SANDBOX_SECCOMP=turbo/,
    );
  });
});

test("the helper arguments carry the configured seccomp mode, cgroup root and resident budget", () => {
  const args = sandboxArgs({
    workspace: "/tmp/ws",
    program: "/work/program",
    cpuTimeSec: 2,
    memoryKb: 1024,
    fileSizeBytes: 4096,
    processCount: 4,
    residentKb: 65536,
    seccompMode: "allowlist",
    cgroupRoot: "/sys/fs/cgroup/cplus",
    argv: ["a", "b"],
  });
  assert.equal(args.includes("--seccomp"), true);
  assert.equal(args[args.indexOf("--seccomp") + 1], "allowlist");
  assert.equal(args[args.indexOf("--cgroup-root") + 1], "/sys/fs/cgroup/cplus");
  assert.equal(args[args.indexOf("--resident-kb") + 1], "65536");
  const fallback = sandboxArgs({
    workspace: "/tmp/ws",
    program: "/work/program",
    cpuTimeSec: null,
    memoryKb: null,
    fileSizeBytes: null,
    processCount: null,
    argv: [],
  });
  assert.equal(fallback.includes("--seccomp"), false);
  assert.equal(fallback.includes("--cgroup-root"), false);
  assert.equal(fallback.includes("--resident-kb"), false);
});

test("a sandboxed deployment refuses to start when the helper is missing or fails its probe", () => {
  const dir = scratch("refuse");
  const failing = path.join(dir, "failing-helper");
  writeFileSync(failing, '#!/bin/sh\necho "cplus-sandbox: unshare(CLONE_NEWUSER): Operation not permitted" >&2\nexit 125\n', {
    mode: 0o755,
  });
  chmodSync(failing, 0o755);
  try {
    for (const helper of [path.join(dir, "missing-helper"), failing]) {
      const result = spawnSync(process.execPath, [SERVICE_BIN, "--port", "0"], {
        cwd: SERVICE_DIR,
        env: { ...process.env, CPLUS_API_KEYS: "", CPLUS_API_EXECUTION: "sandboxed", CPLUS_API_SANDBOX: helper },
        encoding: "utf8",
        timeout: 10_000,
      });
      assert.notEqual(result.status, 0, `startup must fail for ${helper}`);
      assert.match(`${result.stdout}${result.stderr}`, /sandbox is unavailable/);
    }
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
