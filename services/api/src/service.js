import { mkdtempSync, readFileSync, rmSync, statSync, writeFileSync } from "node:fs";
import { randomBytes } from "node:crypto";
import os from "node:os";
import path from "node:path";
import { ArtifactStore } from "./artifacts.js";
import { problems } from "./problem.js";
import { classify, compilerArgs, readSanitizers, readToolchainVersion, toolchainInfo } from "./pipeline.js";
import { parseDiagnostics } from "./diagnostics.js";
import { runToolchain } from "./toolchain.js";
import { ENFORCED_LIMITS, UNENFORCED_LIMITS, executeProgram, isolationFor, sandboxReport } from "./executor.js";
import { LIMITS } from "./config.js";
import { assertRequest } from "./validate.js";

const INLINE_LIMIT = 16 * 1024;
const BACKEND_LOG_LIMIT = 8 * 1024;
const COMPILE_FILE_SIZE_BYTES = 4 * 1024 * 1024;

export function newRequestId() {
  return "req_" + randomBytes(16).toString("hex").slice(0, 26);
}

function cancelledWhileQueued() {
  return Object.assign(new Error("cancelled while queued"), { cancelled: true });
}

/**
 * The warning policy that actually reached the toolchain, which is not always
 * the requested one: warnings are fatal by default in safe mode, while
 * `legacy_c` never promotes them unless `-Werror` is explicit and this service
 * never sends it. Reporting the effective value is what stops a `PASS` under
 * `warnings_as_errors: false` from being read as "the program is clean".
 */
function effectiveWarningsAsErrors(options) {
  return options.mode === "safe" && options.warnings_as_errors;
}

/**
 * A sanitizer runtime reserves a shadow address space of its own — ASan maps
 * tens of terabytes of virtual memory before `main` runs — so an address-space
 * ceiling would refuse to start every sanitized program and the compiler's own
 * sanitizer probe, and report a working sanitizer as unusable. The sampled
 * resident budget still applies to those runs; only the kernel VA ceiling is
 * skipped, and `execution.sandbox.rlimits` says so by leaving `address_space`
 * out.
 */
function addressSpaceCeiling(request, config) {
  return request.options.sanitizers.length > 0 ? null : config.compileMemoryMb * 1024;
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
    // A caller that disconnects while still queued behind admission must not
    // wait for a slot, and must not be handed one later.
    if (signal?.aborted) return Promise.reject(cancelledWhileQueued());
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
            reject(cancelledWhileQueued());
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
  let accepted = 0;

  const sweeper = setInterval(() => artifacts.sweep(), config.sweepIntervalMs);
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
      execution: config.executionEnabled
        ? {
            runnable_targets: ["native_host"],
            native: config.executionSandboxed ? "sandboxed" : "bounded_child_process",
            isolation: isolationFor(config.executionSandboxed),
            enforced_limits: ENFORCED_LIMITS,
            unenforced_limits: UNENFORCED_LIMITS,
          }
        : {
            runnable_targets: [],
            native: "disabled",
            isolation: "none_compile_only",
            enforced_limits: [],
            unenforced_limits: ENFORCED_LIMITS,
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
          process_count: LIMITS.max_limits.process_count.max,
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
    checks.push(
      !config.executionEnabled
        ? {
            name: "execution_sandbox",
            status: "unavailable",
            detail: "execution disabled in this deployment: /v1/run compiles but never executes submitted code",
          }
        : config.executionSandboxed
        ? {
            name: "execution_sandbox",
            status: "ok",
            detail:
              "Linux user/mount/net/pid/ipc/uts namespaces, seccomp syscall denylist, non-root identity, " +
              "private workspace, read-only runtime libraries, rlimits and sampled memory/process/output/wall limits",
          }
        : {
            name: "execution_sandbox",
            status: "degraded",
            detail:
              "child process, own process group, cpu/memory/process-count/file-size/output/wall limits; " +
              "filesystem and network are not denied",
          },
    );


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
      throw cancelledWhileQueued();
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
          // The compile worker is not the submitted program: it gets the
          // request's wall budget as a per-process CPU ceiling and the
          // deployment's own address-space ceiling, so a source that makes the
          // compiler allocate without bound stops here instead of taking the
          // host down. Both are inherited by what the compiler spawns (the
          // backend `clang`, the sanitizer probe program).
          cpuTimeSec: Math.ceil(request.limits.wall_time_ms / 1000),
          fileSizeBlocks: Math.ceil(COMPILE_FILE_SIZE_BYTES / 512),
          addressSpaceKb: addressSpaceCeiling(request, config),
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
      const probeRan =
        outcome.status === "PASS" ||
        outcome.status === "FAIL" ||
        (outcome.status === "UNSUPPORTED" && outcome.reason === "sanitizer_unavailable_on_host");
      const result = {
        request_id: request.requestId,
        api_version: config.apiVersion,
        status: outcome.status,
        reason: outcome.reason,
        diagnostics: parsed.diagnostics,
        diagnostics_truncated: parsed.truncated,
        diagnostics_omitted: parsed.omitted,
        backend_log: backendLog,
        backend_log_truncated: run.stderrTruncated || run.stderr.length > BACKEND_LOG_LIMIT,
        safety: {
          memory_safety_checked:
            request.options.mode === "safe" &&
            request.target === "native_host" &&
            (outcome.status === "PASS" || outcome.status === "FAIL"),
          legacy_c: request.options.mode === "legacy_c",
          strict: request.options.strict,
          warnings_as_errors: effectiveWarningsAsErrors(request.options),
          limits_only: outcome.status === "UNKNOWN" && outcome.reason === "analysis_budget_exhausted",
          sanitizer_probe_executed: command === "build" && request.options.sanitizers.length > 0 && probeRan,
        },
        artifact: null,
        toolchain: info,
        limits_applied: {
          wall_time_ms: request.limits.wall_time_ms,
          cpu_time_ms: request.limits.cpu_time_ms,
          memory_mb: request.limits.memory_mb,
          process_count: request.limits.process_count,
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
        // `c+ -fsyntax-only` reports success as "check: <file> ok" on stdout. Exit 0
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
        warnings_as_errors: effectiveWarningsAsErrors(request.options),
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

  function notRun(reason) {
    return {
      status: "NOT_RUN",
      reason,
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
      sandbox: sandboxReport({
        sandboxed: config.executionSandboxed,
        seccompMode: config.sandboxSeccomp,
        cgroupRoot: config.sandboxCgroup,
      }),
    };
  }

  async function executeCompiled(request, compiled, deadline, signal) {
    const found = artifacts.get(compiled.artifact.artifact_id);
    if (found.status !== "ok") throw problems.internal("the compiled artifact vanished before it could be executed");
    const workspace = mkdtempSync(path.join(os.tmpdir(), "cplus-run-"));
    try {
      const programPath = path.join(workspace, "program");
      writeFileSync(programPath, found.bytes, { mode: 0o700 });
      const sanitized = request.options.sanitizers.length > 0;
      const outcome = await executeProgram({
        programPath,
        cwd: workspace,
        argv: request.args,
        stdin: request.stdin,
        timeoutMs: Math.max(100, deadline - Date.now()),
        cpuTimeMs: request.limits.cpu_time_ms,
        memoryMb: request.limits.memory_mb,
        processCount: request.limits.process_count,
        sanitized,
        outputBytes: request.limits.output_bytes,
        sampleIntervalMs: config.sampleIntervalMs,
        signal,
        sandboxed: config.executionSandboxed,
        sandboxHelper: config.sandbox?.helperPath ?? null,
        sandboxSeccomp: config.sandboxSeccomp,
        sandboxCgroup: config.sandboxCgroup,
      });
      return {
        executionMs: outcome.durationMs,
        execution: {
          status: outcome.status,
          reason: outcome.reason,
          exit_code: outcome.exit_code,
          signal: outcome.signal,
          timed_out_at_ms: outcome.status === "TIMEOUT" ? outcome.timed_out_at_ms : null,
          limit_kind: outcome.limit_kind,
          stdout: outcome.stdout,
          stderr: outcome.stderr,
          stdout_truncated: outcome.stdoutTruncated,
          stderr_truncated: outcome.stderrTruncated,
          cpu_time_ms: null,
          wall_time_ms: outcome.durationMs,
          peak_memory_kb: outcome.peakMemoryKb,
          isolation: isolationFor(config.executionSandboxed),
          sandbox: sandboxReport({
            addressSpace: !sanitized,
            sandboxed: config.executionSandboxed,
            seccompMode: config.sandboxSeccomp,
            cgroupRoot: config.sandboxCgroup,
          }),
        },
      };
    } finally {
      rmSync(workspace, { recursive: true, force: true });
    }
  }

  async function run(raw, signal, requestId) {
    const startedAt = Date.now();
    const request = { ...assertRequest("run", raw), requestId };
    const deadline = startedAt + request.limits.wall_time_ms;
    const compiled = await compileNormalized({ ...request, emit: "executable" }, signal);
    const result = {
      request_id: requestId,
      api_version: config.apiVersion,
      compile: compiled,
      execution: null,
      toolchain: compiled.toolchain,
      limits_applied: compiled.limits_applied,
      timing: { ...compiled.timing, execution_ms: null, total_ms: Date.now() - startedAt },
    };

    if (compiled.status !== "PASS" || !compiled.artifact) {
      result.execution = notRun(compiled.status === "UNSUPPORTED" ? "target_not_runnable" : "compile_failed");
      return result;
    }
    if (!config.executionEnabled) {
      result.execution = notRun("native_execution_disabled");
      return result;
    }

    const executed = await executeCompiled(request, compiled, deadline, signal);
    result.execution = executed.execution;
    result.timing.execution_ms = executed.executionMs;
    result.timing.total_ms = Date.now() - startedAt;
    return result;
  }

  function artifact(id) {
    const found = artifacts.get(id);
    if (found.status === "missing") throw problems.notFound();
    if (found.status === "expired") throw problems.gone();
    return found;
  }

  /**
   * Admission control counts every accepted request, queued or executing.
   * Counting only executing ones could never trip the gate, because the
   * semaphore already bounds them to `maxConcurrentJobs`.
   */
  function admit() {
    if (accepted >= 4 * config.maxConcurrentJobs) return false;
    accepted += 1;
    return true;
  }

  function close() {
    clearInterval(sweeper);
    artifacts.close();
  }

  return {
    version,
    health,
    check,
    compile,
    run,
    artifact,
    admit,
    release: () => {
      accepted -= 1;
    },
    close,
  };
}
