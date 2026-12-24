import { API_VERSION } from "./config.js";
import { runToolchain } from "./toolchain.js";
import { parseDiagnostics } from "./diagnostics.js";

const CAPABILITY = [
  {
    pattern: /sanitizer '([a-z]+)' is not supported by the selected backend/i,
    status: "UNSUPPORTED",
    reason: "sanitizer_unavailable_on_host",
  },
  {
    pattern: /unsupported sanitizer combination/i,
    status: "UNSUPPORTED",
    reason: "documented_flag_conflict",
  },
];

const INFRASTRUCTURE = [
  /cannot create a unique temporary/i,
  /cannot read '/i,
  /cannot write temporary file/i,
  /cannot write '/i,
  /cannot locate the C\+ source tree/i,
  /failed to execute/i,
  /permission denied/i,
];

export function compilerArgs({ request, filename, command, outputPath, loweredPath }) {
  const args = [command, filename];
  if (request.options.mode === "legacy_c") args.push("--legacy-c");
  if (request.options.opt === "release") args.push("--release");
  if (request.options.strict) args.push("--strict");
  // Warnings are fatal by default, so only the opt-out needs a flag; `-Werror`
  // would be redundant and is documented as accepted only for compatibility.
  if (request.options.warnings_as_errors === false) args.push("--no-werror");
  if (request.options.auto_runtime) args.push("--auto-runtime");
  if (request.options.sanitizers.length > 0) args.push(`--sanitize=${request.options.sanitizers.join(",")}`);
  for (const define of request.options.defines) args.push(`-D${define}`);
  if (command === "build") {
    if (outputPath && request.emit === "object") args.push("-c", "-o", outputPath);
    else if (outputPath && request.emit === "assembly") args.push("-S", "-o", outputPath);
    else if (outputPath) args.push("-o", outputPath);
  }
  if (loweredPath) args.push("--emit-c", loweredPath);
  return args;
}

/**
 * A verdict is only a verdict about the *program* when the toolchain reported a
 * located diagnostic. Driver-level refusals (no file, no line) say something
 * about the request or the build, so they are classified before any FAIL: an
 * unavailable sanitizer must never surface as "your program is broken".
 */
export function classify(run, parsed) {
  if (run.aborted) return { status: "CANCELLED", reason: null };
  if (run.timedOut) return { status: "UNKNOWN", reason: "analysis_budget_exhausted" };
  if (run.outputExceeded) return { status: "UNKNOWN", reason: "output_limit_exceeded" };
  if (run.signal) return { status: "UNKNOWN", reason: "analyzer_crashed" };

  const text = run.stderr;
  const located = parsed.diagnostics.some((diagnostic) => diagnostic.origin !== "driver" && diagnostic.severity !== "note");
  const driverLevel = parsed.diagnostics.some((diagnostic) => diagnostic.origin === "driver");

  if (run.code !== 0 && !located) {
    for (const entry of CAPABILITY) {
      if (entry.pattern.test(text)) return { status: entry.status, reason: entry.reason };
    }
    for (const pattern of INFRASTRUCTURE) {
      if (pattern.test(text)) return { status: "INFRASTRUCTURE", reason: "toolchain_io_failure" };
    }
  }

  if (run.code === 0) return { status: "PASS", reason: null };
  if (parsed.hadError && located) return { status: "FAIL", reason: null };
  if (driverLevel) return { status: "UNSUPPORTED", reason: "toolchain_refused_request" };
  if (parsed.hadError) return { status: "FAIL", reason: null };
  return { status: "UNKNOWN", reason: "unclassified_failure" };
}

function versionLabel(value) {
  const text = String(value ?? "").trim();
  if (!text) return null;
  return /^C\+\b/.test(text) ? text : `C+ ${text}`;
}

function parsedVersionJson(output) {
  if (!output.startsWith("{")) return null;
  try {
    const parsed = JSON.parse(output);
    return parsed && parsed.schema === "cplus.version/1" ? parsed : null;
  } catch {
    return null;
  }
}

export function toolchainInfo(versionOutput) {
  const output = (versionOutput ?? "").trim();
  const reported = parsedVersionJson(output);
  if (reported) {
    const version = versionLabel(reported.compiler_version) ?? "C+ unknown";
    return {
      compiler: {
        version,
        language_version: versionLabel(reported.language_version ?? reported.compiler_version) ?? version,
        git_sha: reported.git_sha ?? process.env.CPLUS_API_GIT_SHA ?? null,
        build_id: reported.build_id ?? null,
      },
      backend: { family: "clang", version: null, sanitizer_runtime: null },
      frontend: { id: "native_cplus", parity: "full_safety_analysis" },
      api_version: API_VERSION,
    };
  }
  const firstLine = output.split("\n")[0]?.trim() || "C+ unknown";
  return {
    compiler: {
      version: firstLine,
      language_version: firstLine.replace(/^C\+\s*/, "C+ "),
      git_sha: process.env.CPLUS_API_GIT_SHA ?? null,
      build_id: null,
    },
    backend: { family: "clang", version: null, sanitizer_runtime: null },
    frontend: { id: "native_cplus", parity: "full_safety_analysis" },
    api_version: API_VERSION,
  };
}

export async function readToolchainVersion(config) {
  const options = {
    executable: config.toolchain,
    cwd: process.env.TMPDIR ?? "/tmp",
    timeoutMs: 5000,
    maxOutputBytes: 16 * 1024,
  };
  let run = await runToolchain({ ...options, args: ["--version", "--format=json"] });
  if (run.code !== 0) run = await runToolchain({ ...options, args: ["--version"] });
  if (run.code !== 0) throw new Error(`toolchain --version failed with code ${run.code}`);
  return toolchainInfo(run.stdout);
}

export function readSanitizers(config) {
  return runToolchain({
    executable: config.toolchain,
    args: ["--print-sanitizers"],
    cwd: process.env.TMPDIR ?? "/tmp",
    timeoutMs: 5000,
    maxOutputBytes: 16 * 1024,
  }).then((run) => {
    const line = run.stdout.split("\n").find((l) => l.startsWith("supported sanitizers:"));
    if (!line) return [];
    return line
      .slice("supported sanitizers:".length)
      .split(",")
      .map((name) => name.trim())
      .filter((name) => ["address", "undefined", "memory", "thread", "leak", "cfi", "integer"].includes(name));
  });
}

export { parseDiagnostics };
