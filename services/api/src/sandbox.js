import { execFileSync } from "node:child_process";
import { accessSync, constants } from "node:fs";
import path from "node:path";
import { fileURLToPath } from "node:url";

const here = path.dirname(fileURLToPath(import.meta.url));

/** Isolation names reported in `capabilities.execution.isolation` and per run. */
export const ISOLATION_SANDBOX = "linux_userns_mountns_netns_seccomp_rlimits";
export const ISOLATION_UNSANDBOXED = "process_group_rlimits";

export function defaultSandboxHelper() {
  return process.env.CPLUS_API_SANDBOX ?? path.resolve(here, "..", "bin", "cplus-sandbox");
}

export const SECCOMP_MODES = ["denylist", "allowlist"];

export function seccompModeFromEnv(raw = process.env.CPLUS_API_SANDBOX_SECCOMP) {
  const mode = (raw ?? "").trim().toLowerCase();
  if (mode === "") return "denylist";
  if (!SECCOMP_MODES.includes(mode)) {
    throw new Error(`CPLUS_API_SANDBOX_SECCOMP=${raw} is not one of ${SECCOMP_MODES.join(", ")}.`);
  }
  return mode;
}

function runProbe(helper) {
  try {
    execFileSync(helper, ["--probe"], {
      timeout: 5000,
      stdio: ["ignore", "pipe", "pipe"],
      env: { PATH: "/usr/bin:/bin", LANG: "C", LC_ALL: "C" },
    });
    return { available: true, reason: null };
  } catch (error) {
    const detail = String(error.stderr ?? error.message ?? error).trim().split("\n")[0].slice(0, 160);
    return { available: false, reason: detail || "sandbox probe failed" };
  }
}

const cache = new Map();

/**
 * Whether this host can enforce the Linux sandbox. Availability is proven by
 * running the helper's `--probe` (user namespace + mount namespace + network
 * namespace + PID namespace + pivot_root + seccomp), never inferred from the
 * kernel version or the presence of a binary. A host that cannot pass the probe
 * reports the reason and keeps unsandboxed execution out of public binds.
 */
export function detectSandbox({ platform = process.platform, helper = defaultSandboxHelper(), probe = runProbe } = {}) {
  if (platform !== "linux") {
    return { available: false, helperPath: helper, reason: `platform ${platform} has no Linux sandbox` };
  }
  try {
    accessSync(helper, constants.X_OK);
  } catch {
    return { available: false, helperPath: helper, reason: `sandbox helper ${helper} is missing or not executable` };
  }
  const key = `${platform}:${helper}`;
  if (!cache.has(key)) {
    const probed = probe(helper);
    cache.set(key, { available: probed.available, helperPath: helper, reason: probed.reason });
  }
  return cache.get(key);
}

export function clearSandboxCache() {
  cache.clear();
}

export function sandboxEnv() {
  return {
    PATH: "/usr/bin:/bin",
    TMPDIR: "/work",
    HOME: "/work",
    LANG: "C",
    LC_ALL: "C",
  };
}

export function sandboxArgs({
  workspace,
  program,
  cpuTimeSec,
  memoryKb,
  fileSizeBytes,
  processCount,
  argv,
  residentKb = null,
  seccompMode = "denylist",
  cgroupRoot = null,
}) {
  const args = ["--workspace", workspace, "--program", program];
  if (cpuTimeSec !== null) args.push("--cpu-seconds", String(cpuTimeSec));
  if (memoryKb !== null) args.push("--memory-kb", String(memoryKb));
  if (fileSizeBytes !== null) args.push("--file-bytes", String(fileSizeBytes));
  if (processCount !== null) args.push("--process-count", String(processCount));
  if (residentKb !== null) args.push("--resident-kb", String(residentKb));
  if (cgroupRoot !== null) args.push("--cgroup-root", cgroupRoot);
  if (seccompMode !== "denylist") args.push("--seccomp", seccompMode);
  args.push("--", ...argv);
  return args;
}
