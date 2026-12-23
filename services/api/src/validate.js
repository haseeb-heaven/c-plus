import { LIMITS } from "./config.js";
import { problems } from "./problem.js";

const FILENAME = /^[A-Za-z0-9][A-Za-z0-9._-]{0,63}$/;
const DEFINE = /^[A-Za-z_][A-Za-z0-9_]*(=[A-Za-z0-9_.+-]+)?$/;
const MODES = new Set(["safe", "legacy_c"]);
const OPTS = new Set(["debug", "release"]);
const SANITIZERS = new Set(["address", "undefined", "memory", "thread", "leak", "cfi", "integer"]);
const TARGETS = new Set(["native_host", "wasm32-wasi"]);
const EMITS = new Set(["executable", "object", "lowered_c", "assembly"]);

const REQUEST_KEYS = new Set(["source", "options", "target", "emit", "limits", "stdin", "args"]);

function issue(location, message, allowed = null) {
  const out = { location, message };
  if (allowed) out.allowed = [...allowed];
  return out;
}

function isPlainObject(value) {
  return typeof value === "object" && value !== null && !Array.isArray(value);
}

function defaultLimits() {
  return {
    wall_time_ms: LIMITS.max_limits.wall_time_ms.default,
    cpu_time_ms: LIMITS.max_limits.cpu_time_ms.default,
    memory_mb: LIMITS.max_limits.memory_mb.default,
    process_count: LIMITS.max_limits.process_count.default,
    output_bytes: LIMITS.max_limits.output_bytes.default,
  };
}

function checkLimits(raw, out) {
  if (raw === undefined) return defaultLimits();
  if (!isPlainObject(raw)) {
    out.push(issue("/limits", "must be an object"));
    return null;
  }
  const applied = {};
  const spec = LIMITS.max_limits;
  for (const [key, value] of Object.entries(raw)) {
    if (!(key in spec)) {
      out.push(issue(`/limits/${key}`, "unknown limit"));
      continue;
    }
    if (!Number.isInteger(value)) {
      out.push(issue(`/limits/${key}`, "must be an integer"));
      continue;
    }
    const range = spec[key];
    if (value < range.min || value > range.max) {
      out.push(issue(`/limits/${key}`, `must be between ${range.min} and ${range.max}`));
      continue;
    }
    applied[key] = value;
  }
  const defaults = defaultLimits();
  return {
    wall_time_ms: applied.wall_time_ms ?? defaults.wall_time_ms,
    cpu_time_ms: applied.cpu_time_ms ?? defaults.cpu_time_ms,
    memory_mb: applied.memory_mb ?? defaults.memory_mb,
    process_count: applied.process_count ?? defaults.process_count,
    output_bytes: applied.output_bytes ?? defaults.output_bytes,
  };
}

function checkOptions(raw, out) {
  if (!isPlainObject(raw)) {
    out.push(issue("/options", "must be an object"));
    return null;
  }
  const options = {
    mode: raw.mode,
    opt: raw.opt ?? "debug",
    strict: raw.strict ?? false,
    warnings_as_errors: raw.warnings_as_errors ?? true,
    sanitizers: raw.sanitizers ?? [],
    auto_runtime: raw.auto_runtime ?? false,
    defines: raw.defines ?? [],
  };
  for (const key of Object.keys(raw)) {
    if (!(key in options)) out.push(issue(`/options/${key}`, "unknown option"));
  }
  if (!MODES.has(options.mode)) out.push(issue("/options/mode", "must be safe or legacy_c", MODES));
  if (!OPTS.has(options.opt)) out.push(issue("/options/opt", "must be debug or release", OPTS));
  if (typeof options.strict !== "boolean") out.push(issue("/options/strict", "must be a boolean"));
  if (typeof options.warnings_as_errors !== "boolean") {
    out.push(issue("/options/warnings_as_errors", "must be a boolean"));
  }
  if (typeof options.auto_runtime !== "boolean") out.push(issue("/options/auto_runtime", "must be a boolean"));
  if (options.strict === true && options.mode === "legacy_c") {
    out.push(issue("/options/strict", "must be false when options.mode is legacy_c"));
  }
  // STRICT mode rejects unverified operations as errors whatever the warning
  // policy says, so `warnings_as_errors: false` cannot take effect there: it
  // would let a caller believe a STRICT build passed with warnings allowed.
  if (options.strict === true && options.warnings_as_errors === false) {
    out.push(issue("/options/warnings_as_errors", "must be true when options.strict is true"));
  }
  if (!Array.isArray(options.sanitizers)) {
    out.push(issue("/options/sanitizers", "must be an array"));
  } else {
    if (options.sanitizers.length > 4) out.push(issue("/options/sanitizers", "at most 4 sanitizers"));
    options.sanitizers.forEach((value, index) => {
      if (!SANITIZERS.has(value)) out.push(issue(`/options/sanitizers/${index}`, "unknown sanitizer", SANITIZERS));
    });
    if (new Set(options.sanitizers).size !== options.sanitizers.length) {
      out.push(issue("/options/sanitizers", "must not repeat a sanitizer"));
    }
  }
  if (!Array.isArray(options.defines)) {
    out.push(issue("/options/defines", "must be an array"));
  } else {
    if (options.defines.length > 64) out.push(issue("/options/defines", "at most 64 definitions"));
    options.defines.forEach((value, index) => {
      if (typeof value !== "string" || !DEFINE.test(value)) {
        out.push(issue(`/options/defines/${index}`, "must be NAME or NAME=VALUE with an identifier grammar"));
      }
    });
  }
  return options;
}

function checkSource(raw, out, state) {
  if (!isPlainObject(raw)) {
    out.push(issue("/source", "must be an object"));
    return null;
  }
  for (const key of Object.keys(raw)) {
    if (key !== "content" && key !== "filename") out.push(issue(`/source/${key}`, "unknown field"));
  }
  const source = { content: raw.content, filename: raw.filename ?? "main.cp" };
  if (typeof source.content !== "string") {
    out.push(issue("/source/content", "must be a string"));
  } else if (Buffer.byteLength(source.content, "utf8") > LIMITS.source_bytes) {
    out.push(issue("/source/content", `must be at most ${LIMITS.source_bytes} bytes`));
    state.oversize = true;
  }
  if (typeof source.filename !== "string" || !FILENAME.test(source.filename)) {
    out.push(
      issue(
        "/source/filename",
        "must be 1-64 characters of [A-Za-z0-9._-] starting with an alphanumeric; it is a label, not a path",
      ),
    );
  }
  return source;
}

export function validateRequest(kind, body) {
  const out = [];
  const state = { oversize: false };
  if (!isPlainObject(body)) {
    return { ok: false, errors: [issue("/", "request body must be a JSON object")] };
  }
  const allowed = kind === "run" ? REQUEST_KEYS : new Set([...REQUEST_KEYS].filter((k) => k !== "stdin" && k !== "args"));
  for (const key of Object.keys(body)) {
    if (!allowed.has(key)) {
      out.push(issue(`/${key}`, "unknown field; the request schema is closed"));
    }
  }

  const source = checkSource(body.source, out, state);
  const options = checkOptions(body.options, out);
  const target = body.target ?? "native_host";
  if (!TARGETS.has(target)) out.push(issue("/target", "must be native_host or wasm32-wasi", TARGETS));

  let emit = "executable";
  if (kind === "compile") {
    emit = body.emit ?? "executable";
    if (!EMITS.has(emit)) out.push(issue("/emit", "unknown emission kind", EMITS));
  } else if (body.emit !== undefined) {
    out.push(issue("/emit", "not accepted by this endpoint"));
  }

  const limits = checkLimits(body.limits, out);

  let stdin = "";
  let args = [];
  if (kind === "run") {
    if (body.stdin !== undefined) {
      if (typeof body.stdin !== "string") out.push(issue("/stdin", "must be a string"));
      else if (Buffer.byteLength(body.stdin, "utf8") > LIMITS.stdin_bytes) {
        out.push(issue("/stdin", `must be at most ${LIMITS.stdin_bytes} bytes`));
        state.oversize = true;
      } else stdin = body.stdin;
    }
    if (body.args !== undefined) {
      if (!Array.isArray(body.args)) out.push(issue("/args", "must be an array"));
      else if (body.args.length > 16) out.push(issue("/args", "at most 16 arguments"));
      else {
        body.args.forEach((value, index) => {
          if (typeof value !== "string" || value.length > 256) {
            out.push(issue(`/args/${index}`, "must be a string of at most 256 characters"));
          }
        });
        args = body.args.filter((value) => typeof value === "string");
      }
    }
  }

  if (out.length > 0) return { ok: false, errors: out, oversize: state.oversize };
  return { ok: true, request: { source, options, target, emit, limits, stdin, args } };
}

export function assertRequest(kind, body) {
  const result = validateRequest(kind, body);
  if (!result.ok) {
    // A body that is merely too big is a size problem (413), not a shape
    // problem (422); the per-field errors still travel so the caller can see
    // which field and how far over it is.
    if (result.oversize) {
      throw problems.tooLarge(
        `source or stdin exceeds the documented limit (source ${LIMITS.source_bytes} bytes, stdin ${LIMITS.stdin_bytes} bytes)`,
        result.errors,
      );
    }
    throw problems.unprocessable(result.errors);
  }
  return result.request;
}
