import http from "node:http";
import https from "node:https";
import { mkdirSync, readFileSync, writeFileSync, readdirSync, existsSync } from "node:fs";
import path from "node:path";
import os from "node:os";
import { schemaFor, validateSchema } from "./schemas.mjs";

export const REPORT_SCHEMA = "cplus-adversarial-report/v1";
export const REGRESSION_SCHEMA = "cplus-adversarial-regression/v1";

/** One HTTP request with a hard wall-clock ceiling; a timed-out probe is a finding, not a hang. */
export function send(baseUrl, request, options = {}) {
  const timeoutMs = options.timeoutMs ?? 60000;
  const base = new URL(baseUrl);
  const transport = base.protocol === "https:" ? https : http;
  // The path is sent verbatim: URL normalization would resolve encoded dot
  // segments on the client and hide the server's own traversal handling.
  const rawPath = request.path.startsWith("/") ? request.path : `/${request.path}`;
  const rawBody = request.body === undefined ? null : Buffer.isBuffer(request.body) ? request.body : Buffer.from(String(request.body), "utf8");
  const headers = { ...(request.headers ?? {}) };
  if (rawBody !== null && !Object.keys(headers).some((key) => key.toLowerCase() === "content-length")) {
    headers["content-length"] = String(rawBody.length);
  }
  if (rawBody !== null && !Object.keys(headers).some((key) => key.toLowerCase() === "content-type")) {
    headers["content-type"] = "application/json";
  }
  const started = Date.now();
  return new Promise((resolve) => {
    let settled = false;
    const finish = (value) => {
      if (settled) return;
      settled = true;
      resolve({ path: request.path, method: request.method, requestHeaders: headers, requestBytes: rawBody?.length ?? 0, latencyMs: Date.now() - started, ...value });
    };
    const req = transport.request(
      {
        protocol: base.protocol,
        hostname: base.hostname,
        port: base.port || (base.protocol === "https:" ? 443 : 80),
        path: rawPath,
        method: request.method ?? "GET",
        headers,
      },
      (res) => {
        const chunks = [];
        res.on("data", (chunk) => chunks.push(chunk));
        res.on("end", () => {
          const raw = Buffer.concat(chunks);
          const text = raw.toString("utf8");
          const contentType = String(res.headers["content-type"] ?? "");
          let json = null;
          let parseError = null;
          if (contentType.includes("json") || /^\s*[{[]/.test(text)) {
            try {
              json = JSON.parse(text);
            } catch (error) {
              parseError = String(error.message ?? error);
            }
          }
          finish({
            status: res.statusCode,
            headers: res.headers,
            contentType,
            text,
            raw,
            json,
            parseError,
            timedOut: false,
            error: null,
          });
        });
      },
    );
    const timer = setTimeout(() => {
      req.destroy(new Error(`probe timed out after ${timeoutMs} ms`));
      finish({ status: null, headers: {}, contentType: "", text: "", json: null, parseError: null, timedOut: true, error: null });
    }, timeoutMs);
    req.on("error", (error) => {
      clearTimeout(timer);
      finish({ status: null, headers: {}, contentType: "", text: "", json: null, parseError: null, timedOut: false, error: String(error.message ?? error) });
    });
    req.on("close", () => clearTimeout(timer));
    if (rawBody !== null) req.write(rawBody);
    req.end();
  });
}

/**
 * Classify one response against the probe's expectation. Returns `{ ok, verdict, detail, schemaErrors }`.
 * Expected statuses are always checked before the shape, and any 5xx or timeout is its own verdict.
 */
export function assertResponse(response, expectation) {
  const probePath = response.path;
  if (response.timedOut) {
    return { ok: false, verdict: "TIMEOUT", detail: `no response within the probe ceiling (${response.latencyMs} ms)` };
  }
  if (response.error) {
    return { ok: false, verdict: "ERROR", detail: `transport error: ${response.error}` };
  }
  if (response.status >= 500) {
    return { ok: false, verdict: "SERVER_ERROR", detail: `HTTP ${response.status}: ${response.text.slice(0, 180)}` };
  }
  const expected = expectation.status;
  if (!expected.includes(response.status)) {
    return { ok: false, verdict: "FAIL", detail: `expected status ${expected.join("/")}, got ${response.status}: ${response.text.slice(0, 200)}` };
  }
  const schemaName =
    expectation.schema !== undefined
      ? expectation.schema
      : response.status === 200
        ? schemaFor(probePath)
        : "problem";
  if (schemaName) {
    if (!response.contentType.includes("json")) {
      return { ok: false, verdict: "MALFORMED_RESPONSE", detail: `expected JSON content-type, got "${response.contentType}"` };
    }
    if (response.parseError !== null || response.json === null) {
      return { ok: false, verdict: "MALFORMED_RESPONSE", detail: `body is not valid JSON: ${response.parseError ?? "empty"}` };
    }
    const schemaErrors = validateSchema(schemaName, response.json);
    if (schemaErrors.length > 0) {
      return { ok: false, verdict: "MALFORMED_RESPONSE", detail: `schema ${schemaName}: ${schemaErrors.slice(0, 4).join("; ")}`, schemaErrors };
    }
  }
  if (expectation.type && response.json?.type !== expectation.type) {
    return { ok: false, verdict: "FAIL", detail: `expected problem type ${expectation.type}, got ${response.json?.type}` };
  }
  if (expectation.check) {
    const problem = expectation.check(response.json, response);
    if (problem) return { ok: false, verdict: "FAIL", detail: problem };
  }
  return { ok: true, verdict: "PASS", detail: expectation.okDetail ?? "response matches the contract" };
}

function isQuotaBearing(request, response) {
  const method = (request.method ?? "GET").toUpperCase();
  if (method !== "POST") return false;
  if (!["/api/check", "/api/compile", "/api/run"].includes(new URL(request.path, "http://x").pathname)) return false;
  if (response.status === null) return true;
  if (response.status === 429 || response.status === 401 || response.status === 411) return false;
  if (response.status === 413 && /request body exceeds/.test(response.text ?? "")) return false;
  if (response.status === 400 && /invalid-request-id/.test(response.text ?? "")) return false;
  return true;
}

class BudgetExceeded extends Error {}

export async function runSuite({ target, baseUrl, probes, maxQuotaPosts, outputDir, env = {}, server = null, regressionDir = null }) {
  const startedAt = new Date();
  const started = Date.now();
  const records = [];
  const state = { quotaPosts: 0, requests: 0 };

  const ctx = {
    target,
    baseUrl,
    get quotaPosts() {
      return state.quotaPosts;
    },
    get maxQuotaPosts() {
      return maxQuotaPosts;
    },
    async send(request, sendOptions = {}) {
      const mutating = ["POST"].includes((request.method ?? "GET").toUpperCase()) && ["/api/check", "/api/compile", "/api/run"].includes(new URL(request.path, baseUrl).pathname);
      if (target === "production" && mutating && state.quotaPosts >= maxQuotaPosts) {
        throw new BudgetExceeded(`production quota budget of ${maxQuotaPosts} POSTs reached`);
      }
      state.requests += 1;
      const response = await send(baseUrl, request, sendOptions);
      if (target === "production" && isQuotaBearing(request, response)) state.quotaPosts += 1;
      return response;
    },
    env,
    server,
  };

  let previousCategory = null;
  for (const probe of probes) {
    const eligible = probe.targets === "both" || probe.targets.includes(target);
    const base = {
      id: probe.id,
      category: probe.category,
      priority: probe.priority,
      description: probe.description,
      cost: probe.cost ?? "none",
      targets: Array.isArray(probe.targets) ? probe.targets : ["local", "production"],
      expectation: probe.expectation ?? null,
      severity: probe.severity ?? null,
    };
    if (!eligible) {
      records.push({ ...base, verdict: "SKIPPED", detail: `not run for target ${target}`, latency_ms: null, status: null, schema_valid: null, request: probe.request ?? null });
      continue;
    }
    const probeStarted = Date.now();
    // Compiler-crash probes each start on a fresh worker so one request that
    // bricks the warm instance cannot cascade into later probes; the poisoning
    // itself is caught by its own dedicated probe.
    if (server?.resetWorker && (probe.category === "compiler-crash" || previousCategory === "compiler-crash")) {
      await server.resetWorker();
    }
    previousCategory = probe.category;
    let result;
    try {
      result = await probe.run(ctx);
    } catch (error) {
      if (error instanceof BudgetExceeded) {
        records.push({ ...base, verdict: "SKIPPED", detail: error.message, latency_ms: null, status: null, schema_valid: null, request: probe.primaryRequest ?? probe.request ?? null });
        continue;
      }
      result = { ok: false, verdict: "ERROR", detail: `probe threw: ${error?.stack ?? error}`, assertions: `probe must not throw: ${error?.message ?? error}` };
    }
    const response = result.response ?? null;
    records.push({
      ...base,
      verdict: result.ok ? "PASS" : result.verdict ?? "FAIL",
      detail: result.detail,
      assertion: result.assertion ?? null,
      latency_ms: response ? response.latencyMs : Date.now() - probeStarted,
      status: response ? response.status : null,
      schema_valid: result.schemaErrors ? result.schemaErrors.length === 0 : response ? true : null,
      content_type: response?.contentType ?? null,
      response_sample: response ? response.text.slice(0, 600) : null,
      requests: result.requests ?? (probe.primaryRequest ?? probe.request ? [probe.primaryRequest ?? probe.request] : []),
      request: probe.primaryRequest ?? probe.request ?? null,
    });
  }

  const counts = {
    total: records.length,
    passed: records.filter((r) => r.verdict === "PASS").length,
    failed: records.filter((r) => r.verdict !== "PASS" && r.verdict !== "SKIPPED").length,
    skipped: records.filter((r) => r.verdict === "SKIPPED").length,
    by_verdict: {},
    by_category: {},
    by_priority: {},
  };
  for (const record of records) {
    counts.by_verdict[record.verdict] = (counts.by_verdict[record.verdict] ?? 0) + 1;
    const cat = (counts.by_category[record.category] ??= { total: 0, passed: 0, failed: 0, skipped: 0 });
    cat.total += 1;
    if (record.verdict === "PASS") cat.passed += 1;
    else if (record.verdict === "SKIPPED") cat.skipped += 1;
    else cat.failed += 1;
    const pri = (counts.by_priority[record.priority] ??= { total: 0, passed: 0, failed: 0, skipped: 0 });
    pri.total += 1;
    if (record.verdict === "PASS") pri.passed += 1;
    else if (record.verdict === "SKIPPED") pri.skipped += 1;
    else pri.failed += 1;
  }

  const finishedAt = new Date();
  const report = {
    schema: REPORT_SCHEMA,
    target,
    base_url: baseUrl,
    started_at: startedAt.toISOString(),
    finished_at: finishedAt.toISOString(),
    duration_ms: Date.now() - started,
    environment: { node: process.version, platform: `${process.platform}-${process.arch}`, hostname: os.hostname() },
    budget: {
      max_quota_posts: target === "production" ? maxQuotaPosts : null,
      quota_posts_used: target === "production" ? state.quotaPosts : null,
      requests_made: state.requests,
    },
    counts,
    findings: records
      .filter((r) => r.verdict !== "PASS" && r.verdict !== "SKIPPED")
      .map((r) => ({
        id: r.id,
        category: r.category,
        priority: r.priority,
        verdict: r.verdict,
        severity: r.severity ?? (r.verdict === "SERVER_ERROR" || r.verdict === "TIMEOUT" || r.verdict === "MALFORMED_RESPONSE" ? "high" : r.priority === "P0" ? "high" : r.priority === "P1" ? "medium" : "low"),
        detail: r.detail,
        assertion: r.assertion,
      })),
    probes: records,
  };

  mkdirSync(outputDir, { recursive: true });
  const stamp = startedAt.toISOString().replace(/[:.]/g, "-");
  const filename = `report-${target}-${stamp}.json`;
  const reportPath = path.join(outputDir, filename);
  writeFileSync(reportPath, `${JSON.stringify(report, null, 2)}\n`);
  writeFileSync(path.join(outputDir, `latest-${target}.json`), `${JSON.stringify(report, null, 2)}\n`);
  writeFileSync(path.join(outputDir, "latest.json"), `${JSON.stringify(report, null, 2)}\n`);

  const fixtureDir = regressionDir ?? path.resolve(outputDir, "..", "regressions");
  mkdirSync(fixtureDir, { recursive: true });
  const written = [];
  for (const record of records) {
    if (record.verdict === "PASS" || record.verdict === "SKIPPED") continue;
    const fixture = {
      schema: REGRESSION_SCHEMA,
      id: record.id,
      category: record.category,
      priority: record.priority,
      target,
      description: record.description,
      recorded_at: finishedAt.toISOString(),
      request: encodeRequest(record.request),
      expectation: record.expectation ?? { status: [422], schema: "problem" },
      observed: { status: record.status, verdict: record.verdict, detail: record.detail, response_sample: record.response_sample },
      assertion: record.assertion ?? record.detail,
    };
    const file = path.join(fixtureDir, `${record.id}.json`);
    writeFileSync(file, `${JSON.stringify(fixture, null, 2)}\n`);
    written.push(`tests/adversarial/api/regressions/${record.id}.json`);
  }

  return { report, reportPath, regressions: written };
}

/** Large bodies are stored as a recipe so a fixture stays reviewable while rebuilding the exact bytes. */
export function encodeRequest(request) {
  if (!request) return null;
  const encoded = { method: request.method ?? "GET", path: request.path, headers: request.headers ?? {} };
  if (request.body === undefined) return encoded;
  const text = Buffer.isBuffer(request.body) ? request.body.toString("base64") : String(request.body);
  if (Buffer.byteLength(String(request.body), "utf8") > 32 * 1024) {
    encoded.body_recipe = request.bodyRecipe ?? { kind: "raw-omitted", bytes: Buffer.byteLength(String(request.body), "utf8") };
  } else if (Buffer.isBuffer(request.body)) {
    encoded.body_base64 = text;
  } else {
    encoded.body = text;
  }
  return encoded;
}

export function decodeRequest(encoded) {
  if (!encoded) return null;
  const request = { method: encoded.method, path: encoded.path, headers: encoded.headers ?? {} };
  if (encoded.body !== undefined) request.body = encoded.body;
  else if (encoded.body_base64 !== undefined) request.body = Buffer.from(encoded.body_base64, "base64");
  else if (encoded.body_recipe) request.body = materializeRecipe(encoded.body_recipe);
  return request;
}

export function materializeRecipe(recipe) {
  if (recipe.kind === "json-pad") {
    const base = JSON.stringify(recipe.fields);
    const marker = `"${recipe.key}":""`;
    if (!base.includes(marker)) return base;
    return base.replace(marker, `"${recipe.key}":"${recipe.pad.repeat(recipe.count)}"`);
  }
  if (recipe.kind === "source-pad") {
    const body = { source: { content: recipe.head + recipe.pad.repeat(recipe.count) + recipe.tail, filename: recipe.filename ?? "main.cp" } };
    if (recipe.stdin !== undefined) body.stdin = recipe.stdin;
    return JSON.stringify(body);
  }
  if (recipe.kind === "repeat") return recipe.pad.repeat(recipe.count);
  if (recipe.kind === "raw-omitted") return "";
  return "";
}

export function listRegressions(dir) {
  if (!existsSync(dir)) return [];
  return readdirSync(dir)
    .filter((name) => name.endsWith(".json"))
    .sort()
    .map((name) => ({ name, fixture: JSON.parse(readFileSync(path.join(dir, name), "utf8")) }));
}
