import { mkdtempSync, readFileSync, rmSync, statSync, writeFileSync } from "node:fs";
import { randomBytes } from "node:crypto";
import os from "node:os";
import path from "node:path";
import { ArtifactStore } from "./artifacts.js";
import { problems } from "./problem.js";
import { classify, compilerArgs, readSanitizers, readToolchainVersion, toolchainInfo } from "./pipeline.js";
import { parseDiagnostics } from "./diagnostics.js";
import { runToolchain } from "./toolchain.js";
import { LIMITS } from "./config.js";
import { assertRequest } from "./validate.js";

const INLINE_LIMIT = 16 * 1024;
const BACKEND_LOG_LIMIT = 8 * 1024;

export function newRequestId() {
  return "req_" + randomBytes(16).toString("hex").slice(0, 26);
}

function nowIso() {
  return new Date().toISOString();
}

class Semaphore {
  constructor(max) {
    this.max = max;
    this.active = 0;
    this.waiting = [];
  }

  get depth() {
    return this.waiting.length;
  }

  acquire(signal) {
    if (this.active < this.max) {
      this.active += 1;
      return Promise.resolve();
    }
    return new Promise((resolve, reject) => {
      const waiter = () => {
        this.active += 1;
        resolve();
      };
      this.waiting.push(waiter);
      signal?.addEventListener?.(
        "abort",
        () => {
          const index = this.waiting.indexOf(waiter);
          if (index >= 0) {
            this.waiting.splice(index, 1);
            reject(Object.assign(new Error("cancelled while queued"), { cancelled: true }));
          }
        },
        { once: true },
      );
    });
  }

  release() {
    this.active -= 1;
    const next = this.waiting.shift();
    if (next) next();
  }
}

export function createService(config) {
  const artifacts = new ArtifactStore({ dir: config.artifactDir, ttlMs: config.artifactTtlMs });
  const semaphore = new Semaphore(config.maxConcurrentJobs);
  const startedAt = Date.now();
  const cache = { toolchain: null, sanitizers: null, checkedAt: 0 };

  const sweeper = setInterval(() => artifacts.sweep(), Math.min(config.artifactTtlMs, 60_000));
  sweeper.unref?.();

  async function refreshToolchain(force = false) {
    if (!force && cache.toolchain && Date.now() - cache.checkedAt < 60_000) return cache;
    cache.toolchain = await readToolchainVersion(config);
    cache.sanitizers = await readSanitizers(config).catch(() => []);
    cache.checkedAt = Date.now();
    return cache;
  }

  function capabilities() {
    const sanitizers = cache.sanitizers ?? [];
    return {
      targets: ["native_host"],
      emit_kinds: ["executable", "object", "lowered_c", "assembly"],
      sanitizers,
      modes: ["safe", "legacy_c"],
      optimizations: ["debug", "release"],
      execution: {
        runnable_targets: [],
        native: "disabled",
        isolation: "none_compile_only",
      },
    };
  }

  async function version() {
    let info;
    try {
      info = await refreshToolchain();
    } catch (error) {
      throw problems.workerUnavailable(`cannot read the toolchain version: ${String(error.message ?? error).slice(0, 200)}`);
    }
    return {
      api: { version: config.apiVersion, prefix: "/v1" },
      compiler: info.toolchain,
      capabilities: capabilities(),
      limits: {
        source_bytes: LIMITS.source_bytes,
        stdin_bytes: LIMITS.stdin_bytes,
        max_limits: {
          wall_time_ms: LIMITS.max_limits.wall_time_ms.max,
          cpu_time_ms: LIMITS.max_limits.cpu_time_ms.max,
          memory_mb: LIMITS.max_limits.memory_mb.max,
          output_bytes: LIMITS.max_limits.output_bytes.max,
        },
        artifact_ttl_seconds: Math.round(config.artifactTtlMs / 1000),
      },
      features: ["artifact_download"],
    };
  }

  async function health() {
    const checks = [];
    let toolchainOk = false;
    try {
      await refreshToolchain();
      toolchainOk = true;
      checks.push({ name: "toolchain", status: "ok" });
    } catch (error) {
      checks.push({ name: "toolchain", status: "unavailable", detail: String(error.message ?? error) });
    }
    checks.push({
      name: "compile_workers",
      status: semaphore.active < semaphore.max ? "ok" : "degraded",
      detail: `${semaphore.active}/${semaphore.max} busy, ${semaphore.depth} queued`,
    });
    checks.push({
      name: "artifact_store",
      status: artifacts.writable() ? "ok" : "unavailable",
    });
    checks.push({
      name: "execution_sandbox",
      status: "unavailable",
      detail: "no sandbox in this build: /v1/run compiles but never executes submitted code",
    });

    const blocking = checks.some((check) => check.status === "unavailable" && check.name !== "execution_sandbox");
    return {
      status: blocking ? "unavailable" : "ok",
      checks,
      queue: { depth: semaphore.depth, oldest_wait_ms: 0 },
      uptime_seconds: Math.floor((Date.now() - startedAt) / 1000),
      api_version: config.apiVersion,
    };
  }

  function planCommand(request, workspace) {
    const command = request.emit === "lowered_c" ? "check" : "build";
    const outputPath = command === "build" ? path.join(workspace, "artifact.out") : null;
    const loweredPath = request.emit === "lowered_c" ? path.join(workspace, "artifact.lowered.c") : null;
    return { command, outputPath, loweredPath };
  }

  async function analyze(kind, request, signal) {
    const info = (await refreshToolchain().catch(() => ({ toolchain: toolchainInfo(null) }))).toolchain;
    const queuedAt = Date.now();
    try {
      await semaphore.acquire(signal);
    } catch {
      throw Object.assign(new Error("cancelled while queued"), { cancelled: true });
    }
    const queueMs = Date.now() - queuedAt;
    const workspace = mkdtempSync(path.join(os.tmpdir(), "cplus-api-"));
    try {
      const filename = request.source.filename;
      const inputPath = path.join(workspace, filename);
      writeFileSync(inputPath, request.source.content, { mode: 0o600 });

      const { command, outputPath, loweredPath } =
        kind === "check" ? { command: "check", outputPath: null, loweredPath: null } : planCommand(request, workspace);
      const args = compilerArgs({ request, filename, command, outputPath, loweredPath });

      let run;
      try {
        run = await runToolchain({
          executable: config.toolchain,
          args,
          cwd: workspace,
          timeoutMs: request.limits.wall_time_ms,
          maxOutputBytes: request.limits.output_bytes,
          signal,
        });
      } catch (error) {
        if (error.code === "ENOENT") throw problems.workerUnavailable(`toolchain '${config.toolchain}' is missing`);
        throw problems.internal(`could not start the toolchain: ${error.message}`);
      }

      const parsed = parseDiagnostics(run.stderr);
      const outcome = classify(run, parsed);
      if (outcome.status === "INFRASTRUCTURE") {
        throw problems.internal(`toolchain I/O failure: ${run.stderr.split("\n")[0]?.slice(0, 200) ?? "unknown"}`);
      }

      const backendLog = run.stderr.slice(0, BACKEND_LOG_LIMIT);
      const result = {
        request_id: request.requestId,
        api_version: config.apiVersion,
        status: outcome.status,
        reason: outcome.reason,
        diagnostics: parsed.diagnostics,
        diagnostics_truncated: parsed.truncated,
        diagnostics_omitted: parsed.omitted,
        backend_log: backendLog,
        backend_log_truncated: run.stderr.length > BACKEND_LOG_LIMIT,
        safety: {
          memory_safety_checked:
            request.options.mode === "safe" &&
            request.target === "native_host" &&
            (outcome.status === "PASS" || outcome.status === "FAIL"),
          legacy_c: request.options.mode === "legacy_c",
          strict: request.options.strict,
          limits_only: outcome.status === "UNKNOWN" && outcome.reason === "analysis_budget_exhausted",
          sanitizer_probe_executed: command === "build" && request.options.sanitizers.length > 0,
        },
        artifact: null,
        toolchain: info,
        limits_applied: {
          wall_time_ms: request.limits.wall_time_ms,
          cpu_time_ms: request.limits.cpu_time_ms,
          memory_mb: request.limits.memory_mb,
          output_bytes: request.limits.output_bytes,
          clamped: false,
        },
        timing: {
          queue_ms: queueMs,
          analysis_ms: run.durationMs,
          backend_ms: null,
          execution_ms: null,
          total_ms: Date.now() - queuedAt,
        },
      };

      if (kind === "compile") {
        const produced = loweredPath ?? outputPath;
        const exists = produced && (() => {
          try {
            return statSync(produced).isFile();
          } catch {
            return false;
          }
        })();
        if (outcome.status === "PASS") {
          if (!exists) throw problems.internal("toolchain reported success but produced no artifact");
          const bytes = readFileSync(produced);
          const entry = artifacts.put({ bytes, kind: request.emit, target: request.target });
          const inline =
            entry.textual && bytes.length <= INLINE_LIMIT ? bytes.toString("utf8") : entry.textual ? bytes.subarray(0, INLINE_LIMIT).toString("utf8") : null;
          result.artifact = artifacts.descriptor(entry, inline, entry.textual && bytes.length > INLINE_LIMIT);
        }
      } else if (outcome.status === "PASS" && !run.stdout.includes(" ok")) {
        // `c+ check` reports success as "check: <file> ok" on stdout. Exit 0
        // without that line means the driver skipped the unit, so the verdict
        // is not claimed.

        result.status = "UNKNOWN";
        result.reason = "verdict_not_reported";
        result.safety.memory_safety_checked = false;
      }

      return result;
    } finally {
      semaphore.release();
      rmSync(workspace, { recursive: true, force: true });
    }
  }

  async function check(raw, signal, requestId) {
    const request = { ...assertRequest("check", raw), requestId };
    return analyze("check", request, signal);
  }

  async function unsupportedTarget(request, requestId) {
    return {
      request_id: requestId,
      api_version: config.apiVersion,
      status: "UNSUPPORTED",
      reason: "target_unavailable",
      diagnostics: [],
      diagnostics_truncated: false,
      diagnostics_omitted: 0,
      backend_log: "",
      backend_log_truncated: false,
      safety: {
        memory_safety_checked: false,
        legacy_c: request.options.mode === "legacy_c",
        strict: request.options.strict,
        limits_only: false,
        sanitizer_probe_executed: false,
      },
      artifact: null,
      toolchain: (await refreshToolchain().catch(() => ({ toolchain: toolchainInfo(null) }))).toolchain,
      limits_applied: { ...request.limits, clamped: false },
      timing: { queue_ms: 0, analysis_ms: null, backend_ms: null, execution_ms: null, total_ms: 0 },
    };
  }

  async function compileNormalized(request, signal) {
    if (request.target !== "native_host") return unsupportedTarget(request, request.requestId);
    return analyze("compile", request, signal);
  }

  async function compile(raw, signal, requestId) {
    return compileNormalized({ ...assertRequest("compile", raw), requestId }, signal);
  }

  async function run(raw, signal, requestId) {
    const request = { ...assertRequest("run", raw), requestId };
    const compiled = await compileNormalized({ ...request, emit: "executable" }, signal);
    return {
      request_id: requestId,
      api_version: config.apiVersion,
      compile: compiled,
      execution: {
        status: "NOT_RUN",
        reason: compiled.status === "UNSUPPORTED" ? "target_not_runnable" : compiled.status === "FAIL" ? "compile_failed" : "native_execution_disabled",
        exit_code: null,
        signal: null,
        timed_out_at_ms: null,
        limit_kind: null,
        stdout: "",
        stderr: "",
        stdout_truncated: false,
        stderr_truncated: false,
        cpu_time_ms: null,
        wall_time_ms: 0,
        peak_memory_kb: null,
        isolation: "none_compile_only",
        sandbox: { network: "disabled", filesystem: "private_tmp_readonly_toolchain", ambient_env: "none" },
      },
      toolchain: compiled.toolchain,
      limits_applied: compiled.limits_applied,
      timing: compiled.timing,
    };
  }

  function artifact(id) {
    const found = artifacts.get(id);
    if (found.status === "missing") throw problems.notFound();
    if (found.status === "expired") throw problems.gone();
    return found;
  }

  function close() {
    clearInterval(sweeper);
    artifacts.close();
  }

  return { version, health, check, compile, run, artifact, close, get inFlight() { return semaphore.active; }, get queueDepth() { return semaphore.depth; } };
}

export { nowIso };
