import { runToolchain } from "./toolchain.js";

/**
 * What the executed program actually ran under. Every field is enforced or
 * observed, never aspirational: this host has no filesystem or network denial
 * available to a dependency-free service (`sandbox-exec` needs a hand-written
 * profile whose failure mode is SIGABRT inside the program), so both are
 * reported as reachable rather than claimed as isolated.
 */
export const SANDBOX = {
  network: "enabled",
  filesystem: "not_isolated",
  ambient_env: "none",
  rlimits: ["cpu_time", "file_size", "core"],
  process_group: "isolated",
};

export const ISOLATION = "process_group_rlimits";

/** Limits this build passes to the kernel or enforces itself. */
export const ENFORCED_LIMITS = ["wall_time_ms", "cpu_time_ms", "output_bytes", "file_size", "core"];

/** Limits that are echoed for the caller's information but not enforced here. */
export const UNENFORCED_LIMITS = ["memory_mb", "process_count"];

const PROGRAM_FILE_SIZE_BYTES = 4 * 1024 * 1024;

/**
 * Map one finished child process onto the contract's execution status.
 * `EXITED` carries both the "ran and returned 0" and "ran and returned
 * non-zero" cases, which the contract separates by `exit_code`; a compile
 * `FAIL` and a runtime failure therefore stay distinguishable by construction,
 * because a failed compile never reaches this function at all.
 */
export function classifyExecution(run, { cpuTimeEnforced = false } = {}) {
  const base = { exit_code: null, signal: null, timed_out_at_ms: null, limit_kind: null };
  if (run.aborted) return { ...base, status: "CANCELLED", reason: null };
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
  outputBytes,
  signal,
}) {
  const cpuTimeSec = cpuTimeMs === null ? null : Math.max(1, Math.ceil(cpuTimeMs / 1000));
  const fileSizeBlocks = Math.ceil(PROGRAM_FILE_SIZE_BYTES / 512);
  const run = await runToolchain({
    executable: programPath,
    args: argv,
    cwd,
    timeoutMs,
    maxOutputBytes: outputBytes,
    signal,
    stdin,
    cpuTimeSec,
    fileSizeBlocks,
    combinedOutput: true,
  });
  return { ...run, ...classifyExecution(run, { cpuTimeEnforced: cpuTimeSec !== null }) };
}
