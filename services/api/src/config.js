import { existsSync } from "node:fs";
import path from "node:path";
import { fileURLToPath } from "node:url";

const here = path.dirname(fileURLToPath(import.meta.url));
export const REPO_ROOT = path.resolve(here, "../../..");

/**
 * The repository build is the default so a checkout works out of the box; the
 * bare name is the fallback for a deployment that installs `c+` on PATH. The
 * root is a parameter so both halves are testable without moving a build.
 */
export function defaultToolchain(root = REPO_ROOT) {
  const candidate = path.join(root, "build", "c+");
  return existsSync(candidate) ? candidate : "c+";
}

function intFromEnv(name, fallback) {
  const raw = process.env[name];
  if (!raw) return fallback;
  const value = Number.parseInt(raw, 10);
  return Number.isFinite(value) ? value : fallback;
}

export const LIMITS = {
  source_bytes: 1024 * 1024,
  stdin_bytes: 64 * 1024,
  max_limits: {
    wall_time_ms: { min: 100, max: 10_000, default: 4000 },
    cpu_time_ms: { min: 100, max: 10_000 },
    memory_mb: { min: 16, max: 512, default: 256 },
    output_bytes: { min: 1024, max: 1024 * 1024, default: 64 * 1024 },
  },
  artifact_ttl_seconds: 600,
};

export const API_VERSION = "1.0.0";

const EXECUTION_MODES = new Set(["local", "disabled"]);

/**
 * Execution is a deployment decision, not a request field. It is on by default
 * only where the blast radius is the operator's own machine (loopback, dev
 * mode); anywhere else it stays off unless the operator names it explicitly,
 * because this build bounds a program's resources but does not deny it the
 * filesystem or the network.
 */
function resolveExecution({ explicit, loopback, authMode }) {
  const configured = (process.env.CPLUS_API_EXECUTION ?? "").trim().toLowerCase();
  if (configured && !EXECUTION_MODES.has(configured)) {
    throw new Error(`refusing to start: CPLUS_API_EXECUTION=${configured} is not one of local, disabled.`);
  }
  let mode;
  if (explicit) mode = explicit;
  else if (configured) mode = configured;
  else if (!loopback) {
    throw new Error(
      "refusing to start: a non-loopback bind requires an explicit CPLUS_API_EXECUTION=local or " +
        "CPLUS_API_EXECUTION=disabled. This build enforces CPU, file-size and output limits but denies " +
        "neither filesystem nor network, so the choice is the operator's to make, not a default.",
    );
  } else mode = authMode === "dev" ? "local" : "disabled";
  return { enabled: mode === "local", mode };
}

export function loadConfig(overrides = {}) {
  const host = overrides.host ?? process.env.CPLUS_API_HOST ?? "127.0.0.1";
  const port = overrides.port ?? intFromEnv("CPLUS_API_PORT", 8080);
  const keys = (process.env.CPLUS_API_KEYS ?? "")
    .split(",")
    .map((k) => k.trim())
    .filter(Boolean);

  const authMode = keys.length > 0 ? "keys" : "dev";
  const isLoopback = host === "127.0.0.1" || host === "::1" || host === "localhost";
  if (authMode === "dev" && !isLoopback) {
    throw new Error(
      `refusing to start: no CPLUS_API_KEYS configured and host is ${host}. ` +
        "Set CPLUS_API_KEYS or bind to loopback.",
    );
  }
  const execution = resolveExecution({ explicit: overrides.execution, loopback: isLoopback, authMode });
  const artifactTtlMs = overrides.artifactTtlMs ?? intFromEnv("CPLUS_API_ARTIFACT_TTL_SECONDS", LIMITS.artifact_ttl_seconds) * 1000;

  return {
    host,
    port,
    authMode,
    keys: new Set(keys),
    toolchain: overrides.toolchain ?? process.env.CPLUS_API_TOOLCHAIN ?? defaultToolchain(),
    apiVersion: API_VERSION,
    maxConcurrentJobs: overrides.maxConcurrentJobs ?? intFromEnv("CPLUS_API_MAX_JOBS", 2),
    artifactDir: overrides.artifactDir ?? path.join(process.env.TMPDIR ?? "/tmp", `cplus-api-artifacts-${process.pid}`),
    artifactTtlMs,
    executionEnabled: execution.enabled,
    executionMode: execution.mode,
    sweepIntervalMs: overrides.sweepIntervalMs ?? Math.min(artifactTtlMs, 60_000),
    requestBudgetMs: overrides.requestBudgetMs ?? 12_000,
  };
}
