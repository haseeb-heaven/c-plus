import { API_VERSION, LIMITS } from "../../services/api/src/config.js";
import { parseDiagnostics } from "../../services/api/src/diagnostics.js";
import { problems } from "../../services/api/src/problem.js";

/**
 * The vocabulary here is the `/v1` contract's, not a second dialect: statuses,
 * diagnostic shapes and problem types come from the same modules the native
 * service uses. What differs is the engine, and every response says so.
 */
export { API_VERSION };

export const MAX_ARGS = 16;
export const MAX_ARG_CHARS = 128;
export const BACKEND_LOG_BYTES = 8 * 1024;

/**
 * Compiling one translation unit measured 1.4 s on the reference machine, so
 * these leave room inside a 10 s plan budget and can be tightened (or raised on
 * a plan that allows it) from the deployment's environment.
 */
function budget(name, fallback) {
  const value = Number.parseInt(process.env[name] ?? "", 10);
  return Number.isFinite(value) && value > 0 ? value : fallback;
}

// Measured on the deployed runtime, not on a laptop: a cold compile-and-run took
// 8.6 s there against 0.8 s locally (Clang and LLD are instantiated per
// request), and a program that includes the whole managed-string header ran
// past 15 s. A tighter budget reports TIMEOUT for work that was about to
// finish, so both leave room inside the function's 60 s limit.
export const COMPILE_BUDGET_MS = budget("CPLUS_API_COMPILE_BUDGET_MS", 20000);
export const RUN_BUDGET_MS = budget("CPLUS_API_RUN_BUDGET_MS", 25000);

export const TOOLCHAIN = {
  compiler: {
    version: "C+ wasm bundle",
    language_version: "C+",
    git_sha: process.env.CPLUS_API_GIT_SHA ?? null,
    build_id: null,
  },
  backend: { family: "clang", version: null, sanitizer_runtime: null },
  frontend: { id: "wasm_frontend_llvm_free", parity: "reduced_lowering_only" },
  api_version: API_VERSION,
};

/** A fresh copy of the identity block so no caller can mutate the shared constant. */
export function toolchainIdentity() {
  return {
    compiler: { ...TOOLCHAIN.compiler },
    backend: { ...TOOLCHAIN.backend },
    frontend: { ...TOOLCHAIN.frontend },
    api_version: TOOLCHAIN.api_version,
  };
}

/**
 * The executed program runs under the WASI shim with no preopened directory and
 * a WASI build that has no socket calls at all, which is a real denial rather
 * than the native service's honest "not isolated". The guest module is linked
 * with an engine-enforced maximum on its linear memory, so `memory.grow` fails
 * at the cap and the guest cannot pass it. The wall-clock budget is enforced by
 * terminating the worker thread the program runs in. CPU time is not separately
 * measured or limited: a spinning program consumes CPU until the wall-clock
 * budget terminates it. Peak memory is only reported for runs that returned to
 * the host, since a terminated worker's usage is unmeasured.
 */
export const ISOLATION = "wasi_preview1_no_host_access";
// Must match GUEST_MEMORY_BYTES in website/playground/cplus-wasm/compiler-flags.js,
// which links every guest module with this hard memory maximum.
export const GUEST_MEMORY_BYTES = 64 * 1024 * 1024;
export const GUEST_MEMORY_MB = GUEST_MEMORY_BYTES / (1024 * 1024);
export const SANDBOX = {
  network: "denied",
  filesystem: "wasi_in_memory",
  ambient_env: "none",
  rlimits: ["source_bytes", "stdin_bytes", "output_bytes", "args", "memory_bytes", "wall_time_ms"],
  guest_memory_bytes: GUEST_MEMORY_BYTES,
  process_group: "not_applicable",
};
export const ENFORCED_LIMITS = ["source_bytes", "stdin_bytes", "output_bytes", "args", "wall_time_ms", "memory_mb"];
export const UNENFORCED_LIMITS = ["cpu_time_ms"];

const SAFETY = {
  memory_safety_checked: false,
  legacy_c: false,
  strict: false,
  // The fixed wasm compiler flags never pass -Werror, so claiming warnings are
  // fatal would misstate what reached the backend.
  warnings_as_errors: false,
  limits_only: false,
  sanitizer_probe_executed: false,
};

export function limitsApplied(outputBytes) {
  return {
    source_bytes: LIMITS.source_bytes,
    stdin_bytes: LIMITS.stdin_bytes,
    output_bytes: outputBytes,
    memory_mb: GUEST_MEMORY_MB,
    max_compile_ms: COMPILE_BUDGET_MS,
    max_run_ms: RUN_BUDGET_MS,
  };
}

const OPTION_KEYS = new Set(["mode"]);
const BODY_KEYS = new Set(["source", "options", "stdin", "args", "inline_artifact"]);
const SOURCE_KEYS = new Set(["content", "filename"]);
const FILENAME = /^[A-Za-z0-9][A-Za-z0-9._-]{0,60}\.cp$/;

function field(location, message) {
  return { location, message };
}

/**
 * Request validation mirrors the `/v1` limits and rejects every compiler flag
 * by name: the lowering path takes fixed arguments, so accepting a flag that is
 * then ignored would be a quiet lie about what compiled the program.
 */
export function validateRequest(body) {
  if (body === null || typeof body !== "object" || Array.isArray(body)) {
    throw problems.unprocessable([field("/", "body must be a JSON object")]);
  }
  const unknownBody = Object.keys(body).filter((key) => !BODY_KEYS.has(key));
  if (unknownBody.length > 0) {
    throw problems.unprocessable(
      unknownBody.map((key) => field(`/${key}`, "unknown field; the request schema is closed")),
    );
  }
  const source = body.source;
  if (source === null || typeof source !== "object" || Array.isArray(source)) {
    throw problems.unprocessable([field("/source", "an object with a `content` string is required")]);
  }
  const unknownSource = Object.keys(source).filter((key) => !SOURCE_KEYS.has(key));
  if (unknownSource.length > 0) {
    throw problems.unprocessable(
      unknownSource.map((key) => field(`/source/${key}`, "unknown field; the request schema is closed")),
    );
  }
  const content = source.content;
  if (typeof content !== "string") {
    throw problems.unprocessable([field("/source/content", "must be a string")]);
  }
  const sourceBytes = Buffer.byteLength(content, "utf8");
  if (sourceBytes > LIMITS.source_bytes) {
    throw problems.tooLarge(
      `source is ${sourceBytes} bytes; the limit is ${LIMITS.source_bytes}`,
      [field("/source/content", `must be at most ${LIMITS.source_bytes} bytes`)],
    );
  }
  const filename = source.filename ?? "main.cp";
  if (typeof filename !== "string" || !FILENAME.test(filename)) {
    throw problems.unprocessable([
      field("/source/filename", "must be a *.cp name of 1-64 characters of [A-Za-z0-9._-]"),
    ]);
  }
  const stdin = body.stdin ?? "";
  if (typeof stdin !== "string") {
    throw problems.unprocessable([field("/stdin", "must be a string")]);
  }
  if (Buffer.byteLength(stdin, "utf8") > LIMITS.stdin_bytes) {
    throw problems.tooLarge(`stdin exceeds ${LIMITS.stdin_bytes} bytes`, [
      field("/stdin", `must be at most ${LIMITS.stdin_bytes} bytes`),
    ]);
  }
  const args = body.args ?? [];
  if (!Array.isArray(args)) {
    throw problems.unprocessable([field("/args", "must be an array of strings")]);
  }
  if (args.length > MAX_ARGS) {
    throw problems.unprocessable([field("/args", `accepts at most ${MAX_ARGS} entries`)]);
  }
  args.forEach((arg, index) => {
    if (typeof arg !== "string" || arg.length > MAX_ARG_CHARS) {
      throw problems.unprocessable([
        field(`/args/${index}`, `must be a string of at most ${MAX_ARG_CHARS} characters`),
      ]);
    }
  });

  const options = body.options ?? {};
  if (options === null || typeof options !== "object" || Array.isArray(options)) {
    throw problems.unprocessable([field("/options", "must be an object")]);
  }
  const unsupported = Object.keys(options).filter((key) => !OPTION_KEYS.has(key));
  if (unsupported.length > 0) {
    throw problems.unprocessable(
      unsupported.map((key) =>
        field(
          `/options/${key}`,
          "not supported here: this deployment compiles through the WebAssembly lowering path, which takes no compiler flags",
        ),
      ),
    );
  }
  const mode = options.mode ?? "safe";
  if (mode !== "safe") {
    throw problems.unprocessable([
      field("/options/mode", 'only "safe" is available here; legacy_c needs the native toolchain, which is the self-hosted /v1 service'),
    ]);
  }

  const inlineArtifact = body.inline_artifact ?? false;
  if (typeof inlineArtifact !== "boolean") {
    throw problems.unprocessable([field("/inline_artifact", "must be a boolean; inline base64 is opt-in and off by default")]);
  }

  return { content, filename, stdin, args, inlineArtifact };
}

/** One compile verdict in the `/v1` shape, from the toolchain's own text. */
export function compileVerdict(result) {
  const stderr = result.stderr ?? "";
  const parsed = parseDiagnostics(stderr);
  const locatedError = parsed.hadError;
  const status = result.success ? "PASS" : locatedError ? "FAIL" : "UNKNOWN";
  const reason = status === "UNKNOWN" ? "unclassified_failure" : null;
  return {
    status,
    reason,
    diagnostics: parsed.diagnostics,
    diagnostics_truncated: parsed.truncated,
    diagnostics_omitted: parsed.omitted,
    backend_log: stderr.slice(0, BACKEND_LOG_BYTES),
    backend_log_truncated: stderr.length > BACKEND_LOG_BYTES,
    safety: { ...SAFETY },
    toolchain: toolchainIdentity(),
  };
}

/** One execution block in the `/v1` shape. */
export function executionBlock(executed, wallTimeMs) {
  const truncatedOutput = Boolean(executed.outputExceeded);
  const memoryExceeded = !truncatedOutput && Boolean(executed.memoryExceeded);
  const limitKind = truncatedOutput ? "output_bytes" : memoryExceeded ? "memory" : null;
  const limited = limitKind !== null;
  return {
    status: limited ? "RESOURCE_EXCEEDED" : "EXITED",
    reason: null,
    exit_code: limited ? null : executed.exitCode,
    signal: null,
    timed_out_at_ms: null,
    limit_kind: limitKind,
    stdout: executed.stdout,
    stderr: executed.stderr,
    stdout_truncated: Boolean(executed.stdoutTruncated),
    stderr_truncated: Boolean(executed.stderrTruncated),
    cpu_time_ms: null,
    wall_time_ms: wallTimeMs,
    // WebAssembly memory only grows, so the size after the run is the peak.
    peak_memory_kb: Number.isFinite(executed.guestMemoryBytes) && executed.guestMemoryBytes > 0
      ? Math.round(executed.guestMemoryBytes / 1024)
      : null,
    isolation: ISOLATION,
    sandbox: { ...SANDBOX },
  };
}

export function notRunBlock(reason) {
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
    isolation: ISOLATION,
    sandbox: { ...SANDBOX },
  };
}

export function timedOutBlock(budgetMs) {
  const block = notRunBlock(null);
  block.status = "TIMEOUT";
  block.reason = null;
  block.timed_out_at_ms = budgetMs;
  block.isolation = ISOLATION;
  return block;
}
