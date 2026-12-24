import path from "node:path";
import { runToolchain } from "./toolchain.js";
import { kernelLimitNames } from "./limits.js";
import { ISOLATION_SANDBOX, ISOLATION_UNSANDBOXED, sandboxArgs, sandboxEnv } from "./sandbox.js";
import { countUserProcesses } from "./supervisor.js";

/**
 * What the executed program actually ran under. Every field is enforced or
 * observed, never aspirational: this host has no filesystem or network denial
 * available to a dependency-free service (`sandbox-exec` needs a hand-written
 * profile whose failure mode is SIGABRT inside the program), so both are
 * reported as reachable rather than claimed as isolated.
 */
export function sandboxReport({ addressSpace = true, sandboxed = false, seccompMode = "denylist", cgroupRoot = null } = {}) {
  const rlimits = addressSpace ? kernelLimitNames() : kernelLimitNames().filter((name) => name !== "address_space");
  if (sandboxed) {
    return {
      network: "denied",
      filesystem: "private_workspace",
      ambient_env: "none",
      rlimits,
      process_group: "isolated",
      namespaces: ["user", "mount", "net", "pid", "ipc", "uts"],
      seccomp: seccompMode === "allowlist" ? "allow_list" : "deny_list",
      cgroup: cgroupRoot === null ? "rlimit_fallback" : "v2_delegated",
      identity: "unprivileged_uid_65534",
      runtime_libraries: "read_only",
    };
  }
  return {
    network: "enabled",
    filesystem: "not_isolated",
    ambient_env: "none",
    rlimits,
    process_group: "isolated",
  };
}

export function isolationFor(sandboxed) {
  return sandboxed ? ISOLATION_SANDBOX : ISOLATION_UNSANDBOXED;
}

export const ISOLATION = ISOLATION_UNSANDBOXED;

/**
 * Limits this build enforces. `cpu_time`, address space and file size are set by
 * the kernel on the child; resident memory and process count are sampled on the
 * child's process group, because no portable rlimit expresses either for one run
 * (see `src/supervisor.js`). Wall clock and output are enforced in this process.
 */
export const ENFORCED_LIMITS = [
  "wall_time_ms",
  "cpu_time_ms",
  "memory_mb",
  "process_count",
  "output_bytes",
  "file_size",
  "core",
];

/** Limits that are echoed for the caller's information but not enforced here. */
export const UNENFORCED_LIMITS = [];

const PROGRAM_FILE_SIZE_BYTES = 4 * 1024 * 1024;

/**
 * The kernel's address-space ceiling is a backstop for a burst that outruns a
 * sampling tick, not the budget itself: the budget is resident memory measured
 * every `sampleIntervalMs`, and killing at the exact budget is what lets the
 * response say `limit_kind: memory` instead of guessing from a signal. Four
 * times the budget, never below 256 MiB, leaves room for the loader and the
 * runtime while still stopping an allocation that would take the host down.
 */
const ADDRESS_SPACE_HEADROOM = 4;
const MIN_ADDRESS_SPACE_KB = 256 * 1024;

/**
 * `RLIMIT_NPROC` counts every process the service user owns, so the kernel value
 * is "what this user already has, plus this run's budget". The extra headroom
 * lets the group exceed its budget for one sampling tick, which is how the
 * supervisor gets to name the limit that fired instead of watching the kernel
 * silently refuse a fork.
 */
const PROCESS_COUNT_HEADROOM = 8;

/**
 * Map one finished child process onto the contract's execution status.
 * `EXITED` carries both the "ran and returned 0" and "ran and returned
 * non-zero" cases, which the contract separates by `exit_code`; a compile
 * `FAIL` and a runtime failure therefore stay distinguishable by construction,
 * because a failed compile never reaches this function at all.
 *
 * A stop this service caused (memory, process count, output) reports
 * `signal: null`: the signal that ended the program is the supervisor's, and
 * naming it here would read as the program dying from its own SIGTERM.
 */
export function classifyExecution(run, { cpuTimeEnforced = false } = {}) {
  const base = { exit_code: null, signal: null, timed_out_at_ms: null, limit_kind: null };
  if (run.aborted) return { ...base, status: "CANCELLED", reason: null };
  if (run.breach === "memory") return { ...base, status: "RESOURCE_EXCEEDED", reason: null, limit_kind: "memory" };
  if (run.breach === "process_count") {
    return { ...base, status: "RESOURCE_EXCEEDED", reason: null, limit_kind: "process_count" };
  }
  if (run.timedOut) return { ...base, status: "TIMEOUT", reason: null, timed_out_at_ms: run.durationMs };
  if (run.outputExceeded) return { ...base, status: "RESOURCE_EXCEEDED", reason: null, limit_kind: "output_bytes" };
  if (run.signal === "SIGXFSZ") return { ...base, status: "RESOURCE_EXCEEDED", reason: null, signal: "SIGXFSZ", limit_kind: "file_size" };
  if (run.signal === "SIGXCPU" || (run.signal === "SIGKILL" && cpuTimeEnforced)) {
    return { ...base, status: "RESOURCE_EXCEEDED", reason: null, signal: run.signal, limit_kind: "cpu_time" };
  }
  if (run.signal) return { ...base, status: "SIGNALED", reason: null, signal: run.signal };
  return { ...base, status: "EXITED", reason: null, exit_code: run.code ?? null };
}

/**
 * Run the compiled program. The binary is the only thing executed, in the
 * caller's private workspace, with the same process-group kill and scrubbed
 * environment the compiler worker uses.
 */
export async function executeProgram({
  programPath,
  cwd,
  argv,
  stdin,
  timeoutMs,
  cpuTimeMs,
  memoryMb,
  processCount,
  sanitized = false,
  outputBytes,
  signal,
  sampleIntervalMs = 50,
  sandboxed = false,
  sandboxHelper = null,
  sandboxSeccomp = "denylist",
  sandboxCgroup = null,
}) {
  const cpuTimeSec = cpuTimeMs === null ? null : Math.max(1, Math.ceil(cpuTimeMs / 1000));
  const fileSizeBlocks = Math.ceil(PROGRAM_FILE_SIZE_BYTES / 512);
  const memoryBytes = memoryMb === null ? null : memoryMb * 1024 * 1024;
  const addressSpaceKb =
    memoryBytes === null || sanitized
      ? null
      : Math.ceil(Math.max(memoryBytes * ADDRESS_SPACE_HEADROOM, MIN_ADDRESS_SPACE_KB) / 1024);
  let run;
  if (sandboxed) {
    if (sandboxHelper === null) {
      return {
        status: "NOT_RUN",
        reason: "sandbox_unavailable",
        exit_code: null,
        signal: null,
        timed_out_at_ms: null,
        limit_kind: null,
        stdout: "",
        stderr: "",
        stdoutTruncated: false,
        stderrTruncated: false,
        peakMemoryKb: null,
        durationMs: 0,
        sandboxed: true,
      };
    }
    const args = sandboxArgs({
      workspace: cwd,
      program: `/work/${path.basename(programPath)}`,
      cpuTimeSec,
      memoryKb: addressSpaceKb,
      fileSizeBytes: PROGRAM_FILE_SIZE_BYTES,
      processCount,
      residentKb: memoryMb === null ? null : memoryMb * 1024,
      seccompMode: sandboxSeccomp,
      cgroupRoot: sandboxCgroup,
      argv,
    });
    run = await runToolchain({
      executable: sandboxHelper,
      args,
      cwd,
      timeoutMs,
      maxOutputBytes: outputBytes,
      signal,
      stdin,
      // The helper applies rlimits to the program's process. The supervisor
      // counts the helper and its PID-1 reaper too, so the budget carries two
      // extra slots.
      cpuTimeSec: null,
      fileSizeBlocks: null,
      addressSpaceKb: null,
      processCount: null,
      supervise: {
        memoryBytes,
        processCount: processCount === null ? null : processCount + 2,
        intervalMs: sampleIntervalMs,
      },
      combinedOutput: true,
      directSpawn: true,
      statusPipe: true,
      env: sandboxEnv(),
    });
    const status = sandboxStatusOf(run);
    if (status.failed) {
      return {
        ...run,
        setupError: status.error,
        status: "NOT_RUN",
        reason: "sandbox_setup_failed",
        exit_code: null,
        signal: null,
        timed_out_at_ms: null,
        limit_kind: null,
        sandboxed: true,
      };
    }
  } else {
    const processes = processCount === null ? null : await countUserProcesses();
    const kernelProcessCount = processes === null ? null : processes + processCount + PROCESS_COUNT_HEADROOM;
    run = await runToolchain({
      executable: programPath,
      args: argv,
      cwd,
      timeoutMs,
      maxOutputBytes: outputBytes,
      signal,
      stdin,
      cpuTimeSec,
      fileSizeBlocks,
      addressSpaceKb,
      processCount: kernelProcessCount,
      supervise: { memoryBytes, processCount, intervalMs: sampleIntervalMs },
      combinedOutput: true,
    });
  }
  return { ...run, ...classifyExecution(run, { cpuTimeEnforced: cpuTimeSec !== null }), sandboxed };
}

const SANDBOX_READY = "cplus-sandbox: ready";

/**
 * A sandboxed run is accepted only when the helper wrote its ready marker to
 * the status pipe after installing the seccomp filter. Any other status-pipe
 * line is a setup error, and a helper that exits without the marker (for
 * example a broken binary or a kernel that blocked a setup step) is a setup
 * failure rather than a program result. A stop the supervisor caused is still
 * classified as the limit that stopped it.
 */
function sandboxStatusOf(run) {
  const lines = String(run.setupError ?? "")
    .split("\n")
    .map((line) => line.trim())
    .filter(Boolean);
  const ready = lines.includes(SANDBOX_READY);
  const errors = lines.filter((line) => line !== SANDBOX_READY);
  const stopped = Boolean(run.timedOut || run.aborted || run.breach || run.outputExceeded);
  if (errors.length > 0) return { failed: true, error: errors.join("\n") };
  if (!ready && !stopped) return { failed: true, error: "sandbox helper exited without a ready handshake" };
  return { failed: false, error: null };
}
