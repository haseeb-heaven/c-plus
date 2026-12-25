/*
 * Response-shape validation for the hosted C+ API contract. Every probe
 * checks its response against one of these before looking at status codes, so a
 * 200 with a broken body is a finding rather than a pass.
 */

function isObject(value) {
  return value !== null && typeof value === "object" && !Array.isArray(value);
}

function validate(value, rule, path, errors) {
  if (rule.nullable && value === null) return;
  switch (rule.type) {
    case "string":
      if (typeof value !== "string") errors.push(`${path}: expected string`);
      else if (rule.enum && !rule.enum.includes(value)) errors.push(`${path}: ${JSON.stringify(value)} not in ${rule.enum.join("|")}`);
      else if (rule.minLength !== undefined && value.length < rule.minLength) errors.push(`${path}: shorter than ${rule.minLength}`);
      else if (rule.pattern && !rule.pattern.test(value)) errors.push(`${path}: does not match ${rule.pattern}`);
      return;
    case "number":
      if (typeof value !== "number" || !Number.isFinite(value)) errors.push(`${path}: expected finite number`);
      return;
    case "boolean":
      if (typeof value !== "boolean") errors.push(`${path}: expected boolean`);
      return;
    case "array":
      if (!Array.isArray(value)) {
        errors.push(`${path}: expected array`);
        return;
      }
      if (rule.items) value.forEach((item, index) => validate(item, rule.items, `${path}[${index}]`, errors));
      return;
    case "object":
      if (!isObject(value)) {
        errors.push(`${path}: expected object`);
        return;
      }
      if (rule.fields) {
        for (const [key, fieldRule] of Object.entries(rule.fields)) {
          if (!(key in value)) {
            if (fieldRule.required !== false) errors.push(`${path}.${key}: missing`);
            continue;
          }
          validate(value[key], fieldRule, `${path}.${key}`, errors);
        }
        if (rule.noExtra) {
          for (const key of Object.keys(value)) {
            if (!(key in rule.fields)) errors.push(`${path}.${key}: unexpected field`);
          }
        }
      }
      return;
    default:
      throw new Error(`unknown rule type at ${path}`);
  }
}

const str = (extra = {}) => ({ type: "string", ...extra });
const num = (extra = {}) => ({ type: "number", ...extra });
const bool = (extra = {}) => ({ type: "boolean", ...extra });
const obj = (fields, extra = {}) => ({ type: "object", fields, ...extra });
const arr = (items, extra = {}) => ({ type: "array", items, ...extra });

const diagnostics = arr(
  obj({
    code: str({ nullable: true, required: false }),
    severity: str({ required: false }),
    message: str({ required: false }),
    file: str({ nullable: true, required: false }),
    line: num({ nullable: true, required: false }),
    column: num({ nullable: true, required: false }),
    help: str({ nullable: true, required: false }),
    origin: str({ required: false }),
    notes: arr(obj({}), { required: false }),
  }),
);

const safety = obj({
  memory_safety_checked: bool(),
  legacy_c: bool(),
  strict: bool(),
  warnings_as_errors: bool(),
  limits_only: bool(),
  sanitizer_probe_executed: bool(),
});

const toolchain = obj({
  compiler: obj({
    version: str(),
    language_version: str(),
    git_sha: str({ nullable: true, required: false }),
    build_id: str({ nullable: true, required: false }),
  }),
  backend: obj({ family: str(), version: str({ nullable: true }), sanitizer_runtime: str({ nullable: true }) }),
  frontend: obj({ id: str(), parity: str() }),
  api_version: str(),
});

const limitsApplied = obj({
  source_bytes: num(),
  stdin_bytes: num(),
  output_bytes: num(),
  max_compile_ms: num(),
  max_run_ms: num(),
});

const compileVerdict = obj({
  status: str({ enum: ["PASS", "FAIL", "UNKNOWN"] }),
  reason: str({ nullable: true }),
  diagnostics,
  diagnostics_truncated: bool(),
  diagnostics_omitted: num(),
  backend_log: str(),
  backend_log_truncated: bool(),
  safety,
  toolchain,
});

const verdict = obj({
  request_id: str(),
  api_version: str(),
  ...compileVerdict.fields,
  limits_applied: limitsApplied,
  timing: obj({ total_ms: num() }),
});

const artifact = obj({
  kind: str({ enum: ["wasm_module"] }),
  media_type: str({ enum: ["application/wasm"] }),
  byte_length: num(),
  sha256: str({ pattern: /^[0-9a-f]{64}$/ }),
  artifact_id: str({ nullable: true, required: false }),
  url: str({ nullable: true, required: false }),
  expires_at: str({ nullable: true, required: false }),
  retrieval_unavailable_reason: str({ nullable: true, required: false }),
  inline_base64: str({ nullable: true, required: false }),
  inline_truncated: bool({ required: false }),
  inline_omitted_reason: str({ nullable: true, required: false }),
  inline_limit_bytes: num({ required: false }),
});

const execution = obj({
  status: str({ enum: ["EXITED", "TIMEOUT", "NOT_RUN", "RESOURCE_EXCEEDED"] }),
  reason: str({ nullable: true }),
  exit_code: num({ nullable: true }),
  signal: str({ nullable: true }),
  timed_out_at_ms: num({ nullable: true }),
  limit_kind: str({ nullable: true }),
  stdout: str(),
  stderr: str(),
  stdout_truncated: bool(),
  stderr_truncated: bool(),
  cpu_time_ms: num({ nullable: true }),
  wall_time_ms: num(),
  peak_memory_kb: num({ nullable: true }),
  isolation: str(),
  sandbox: obj({
    network: str(),
    filesystem: str(),
    ambient_env: str(),
    rlimits: arr(str()),
    process_group: str(),
  }),
});

const runBody = obj({
  request_id: str(),
  api_version: str(),
  compile: compileVerdict,
  execution,
  toolchain,
  limits_applied: limitsApplied,
  timing: obj({ total_ms: num() }),
});

export const SCHEMAS = {
  landing: arr(str()),
  version: obj({
    api: obj({ version: str(), prefix: str({ enum: ["/api"] }) }),
    compiler: toolchain,
    capabilities: obj({
      targets: arr(str()),
      emit_kinds: arr(str()),
      modes: arr(str()),
      execution: obj({
        runnable_targets: arr(str()),
        isolation: str(),
        sandbox: obj({
          network: str(),
          filesystem: str(),
          ambient_env: str(),
          rlimits: arr(str()),
          process_group: str(),
        }),
        enforced_limits: arr(str()),
        unenforced_limits: arr(str()),
        time_budget_ms: num(),
      }),
      artifacts: obj(
        {
          default_inline: bool(),
          inline_opt_in_field: str(),
          retrieval_endpoint: str(),
          store: str(),
          bound_to_caller: bool(),
          stateless: str(),
        },
        { required: false },
      ),
    }),
    auth: str({ enum: ["none", "keys"] }),
    limits: obj({
      source_bytes: num(),
      stdin_bytes: num(),
      output_bytes: num(),
      max_inline_artifact_bytes: num(),
      max_body_bytes: num(),
      max_artifact_bytes: num({ required: false }),
      artifact_ttl_seconds: num({ required: false }),
      artifact_store_entries: num({ required: false }),
      artifact_store_bytes: num({ required: false }),
    }),
    rate_limit: obj({ requests: num(), window_seconds: num(), scope: str() }),
    quota: obj({ requests_per_day: num(), reset: str(), scope: str() }),
    retention: obj({
      source: str(),
      artifacts: str(),
      request_logs: str(),
      counters: str(),
    }),
  }),
  health: obj({
    status: str({ enum: ["ok", "unavailable"] }),
    checks: arr(obj({ name: str(), status: str(), detail: str() })),
    api_version: str(),
    runtime: str({ pattern: /^node / }),
    uptime_seconds: num(),
  }),
  check: verdict,
  compile: obj({
    ...verdict.fields,
    artifact: { type: "object", nullable: true, fields: artifact.fields },
  }),
  run: runBody,
  problem: obj({
    type: str({ pattern: /^urn:cplus:problem:[a-z0-9-]+$/ }),
    title: str(),
    status: num(),
    detail: str(),
    instance: str(),
    request_id: str(),
    retryable: bool(),
  }),
  eligibility: arr(str()),
};

export function validateSchema(name, value) {
  const rule = SCHEMAS[name];
  if (!rule) throw new Error(`unknown schema: ${name}`);
  const errors = [];
  validate(value, rule, "$", errors);
  return errors;
}

export function schemaFor(pathname) {
  if (pathname === "/") return "landing";
  if (pathname === "/api/version") return "version";
  if (pathname === "/api/health") return "health";
  if (pathname === "/api/check") return "check";
  if (pathname === "/api/compile") return "compile";
  if (pathname === "/api/run") return "run";
  return null;
}
