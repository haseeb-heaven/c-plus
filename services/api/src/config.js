import { existsSync } from "node:fs";
import path from "node:path";
import { fileURLToPath } from "node:url";

const here = path.dirname(fileURLToPath(import.meta.url));
export const REPO_ROOT = path.resolve(here, "../../..");

function defaultToolchain() {
  const candidate = path.join(REPO_ROOT, "build", "c+");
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

  return {
    host,
    port,
    authMode,
    keys: new Set(keys),
    toolchain: overrides.toolchain ?? process.env.CPLUS_API_TOOLCHAIN ?? defaultToolchain(),
    apiVersion: API_VERSION,
    maxConcurrentJobs: overrides.maxConcurrentJobs ?? intFromEnv("CPLUS_API_MAX_JOBS", 2),
    artifactDir: overrides.artifactDir ?? path.join(process.env.TMPDIR ?? "/tmp", `cplus-api-artifacts-${process.pid}`),
    artifactTtlMs: LIMITS.artifact_ttl_seconds * 1000,
    requestBudgetMs: overrides.requestBudgetMs ?? 12_000,
  };
}
