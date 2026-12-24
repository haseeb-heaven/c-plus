import { assertResponse } from "../lib/harness.mjs";
import { nextIp, httpProbe, getRequest, BOUNDS, HELLO } from "./common.mjs";

const sleep = (ms) => new Promise((resolve) => setTimeout(resolve, ms));

function checkRequest(ip) {
  return {
    method: "POST",
    path: "/api/check",
    headers: { "content-type": "application/json", "x-forwarded-for": ip },
    body: JSON.stringify({ source: { content: BOUNDS, filename: "main.cp" } }),
  };
}

function stripVolatile(json) {
  const copy = JSON.parse(JSON.stringify(json));
  delete copy.request_id;
  delete copy.timing;
  delete copy.instance;
  return copy;
}

function multiStepProbe({ id, category, priority, description, targets = ["local"], expectation, assertion, run }) {
  return {
    id,
    category,
    priority,
    description,
    assertion,
    targets,
    cost: "quota",
    request: null,
    primaryRequest: null,
    expectation,
    async run(ctx) {
      return run.call(this, ctx);
    },
  };
}

export function limitsProbes() {
  return [
    multiStepProbe({
      id: "concurrency-4-checks",
      category: "concurrency",
      priority: "P2",
      description: "Four concurrent check requests all return valid 200 responses with no 5xx.",
      expectation: { status: [200], schema: "check", assertion: "4 concurrent POST /api/check requests all return 200 with a valid check response" },
      assertion: "POST /api/check x4 concurrently (distinct IPs) all return 200 and valid check schemas",
      async run(ctx) {
        const requests = [0, 1, 2, 3].map((i) => checkRequest(`203.0.113.${40 + i}`));
        this.primaryRequest = requests[0];
        const responses = await Promise.all(requests.map((request) => ctx.send(request, { timeoutMs: 30000 })));
        for (let i = 0; i < responses.length; i++) {
          const verdict = assertResponse(responses[i], { status: [200], schema: "check" });
          if (!verdict.ok) {
            return { ok: false, verdict: verdict.verdict, detail: `request ${i}: ${verdict.detail}`, response: responses[i], assertion: this.expectation.assertion };
          }
          if (responses[i].json.status !== "FAIL") {
            return { ok: false, verdict: "FAIL", detail: `request ${i}: expected FAIL verdict for BOUNDS, got ${responses[i].json.status}`, response: responses[i], assertion: this.expectation.assertion };
          }
        }
        const maxLatency = Math.max(...responses.map((r) => r.latencyMs));
        return { ok: true, verdict: "PASS", detail: `4/4 responses valid, max latency ${maxLatency} ms`, response: responses[responses.length - 1] };
      },
    }),
    multiStepProbe({
      id: "concurrency-2-tiny-runs",
      category: "concurrency",
      priority: "P2",
      description: "Two concurrent /api/run executions both compile and exit 0.",
      expectation: { status: [200], schema: "run", assertion: "2 concurrent POST /api/run requests both compile PASS and exit 0" },
      assertion: "POST /api/run x2 concurrently (distinct IPs) both compile PASS and exit 0",
      async run(ctx) {
        const requests = [0, 1].map((i) => ({
          method: "POST",
          path: "/api/run",
          headers: { "content-type": "application/json", "x-forwarded-for": `203.0.113.${60 + i}` },
          body: JSON.stringify({ source: { content: HELLO, filename: "main.cp" } }),
        }));
        this.primaryRequest = requests[0];
        const responses = await Promise.all(requests.map((request) => ctx.send(request, { timeoutMs: 45000 })));
        for (let i = 0; i < responses.length; i++) {
          const verdict = assertResponse(responses[i], { status: [200], schema: "run" });
          if (!verdict.ok) {
            return { ok: false, verdict: verdict.verdict, detail: `request ${i}: ${verdict.detail}`, response: responses[i], assertion: this.expectation.assertion };
          }
          const { compile, execution } = responses[i].json;
          if (compile.status !== "PASS" || execution.status !== "EXITED" || execution.exit_code !== 0) {
            return {
              ok: false,
              verdict: "FAIL",
              detail: `request ${i} of 2 concurrent runs: compile=${compile.status} (${(compile.backend_log || compile.diagnostics?.[0]?.message || "").slice(0, 100)}) execution=${execution.status} exit=${execution.exit_code}`,
              response: responses[i],
              assertion: "two concurrent POST /api/run requests must both compile PASS and exit 0; the worker rejects the second with 'The compiler is already running a program'",
            };
          }
        }
        const detail = responses
          .map((r, i) => `#${i} compile=${r.json.compile.status} execution=${r.json.execution.status} exit=${r.json.execution.exit_code} ${r.latencyMs}ms`)
          .join("; ");
        return { ok: true, verdict: "PASS", detail, response: responses[responses.length - 1] };
      },
    }),
    multiStepProbe({
      id: "rate-limit-enforcement",
      category: "rate-limit",
      priority: "P2",
      description: "The third request from one IP is admitted, the fourth is 429 rate-limited with Retry-After, another IP is unaffected, and the window resets.",
      targets: ["local"],
      expectation: { status: [429], schema: "problem", type: "urn:cplus:problem:rate-limited", assertion: "POST /api/check beyond CPLUS_API_RATE_LIMIT_REQUESTS returns 429 rate-limited with Retry-After; other IP unaffected; window resets" },
      assertion: "with rate limit 3/2 s: requests 1-3 are 200, request 4 is 429 rate-limited, another IP is 200, and after the window the first IP is 200 again",
      async run(ctx) {
        const result = await ctx.server.withLimitEnv(
          { CPLUS_API_RATE_LIMIT_REQUESTS: 3, CPLUS_API_RATE_LIMIT_WINDOW_MS: 2000, CPLUS_API_DAILY_QUOTA: 50 },
          async () => {
            const ip = "203.0.113.101";
            this.primaryRequest = checkRequest(ip);
            for (let i = 1; i <= 3; i++) {
              const response = await ctx.send(this.primaryRequest, { timeoutMs: 20000 });
              const verdict = assertResponse(response, { status: [200], schema: "check" });
              if (!verdict.ok) return { ok: false, verdict: verdict.verdict, detail: `admitted request ${i}: ${verdict.detail}`, response };
              if (response.headers["x-ratelimit-limit"] !== "3") {
                return { ok: false, verdict: "FAIL", detail: `request ${i}: x-ratelimit-limit=${response.headers["x-ratelimit-limit"]}, expected 3`, response };
              }
            }
            const fourth = await ctx.send(this.primaryRequest, { timeoutMs: 20000 });
            const fourthVerdict = assertResponse(fourth, { status: [429], schema: "problem", type: "urn:cplus:problem:rate-limited" });
            if (!fourthVerdict.ok) return { ok: false, verdict: fourthVerdict.verdict, detail: `4th request: ${fourthVerdict.detail}`, response: fourth };
            const retryAfter = Number(fourth.headers["retry-after"]);
            if (!(retryAfter >= 1 && retryAfter <= 2)) {
              return { ok: false, verdict: "FAIL", detail: `retry-after=${fourth.headers["retry-after"]} is outside 1..2 s for a 2 s window`, response: fourth };
            }
            const other = await ctx.send(checkRequest("203.0.113.102"), { timeoutMs: 20000 });
            const otherVerdict = assertResponse(other, { status: [200], schema: "check" });
            if (!otherVerdict.ok) return { ok: false, verdict: otherVerdict.verdict, detail: `other IP: ${otherVerdict.detail}`, response: other };
            await sleep(2300);
            const reset = await ctx.send(this.primaryRequest, { timeoutMs: 20000 });
            const resetVerdict = assertResponse(reset, { status: [200], schema: "check" });
            if (!resetVerdict.ok) return { ok: false, verdict: resetVerdict.verdict, detail: `after window: ${resetVerdict.detail}`, response: reset };
            return { ok: true, verdict: "PASS", detail: "3 admitted, 4th 429 rate-limited with retry-after, other IP 200, window reset restores access", response: fourth };
          },
        );
        return result;
      },
    }),
    multiStepProbe({
      id: "quota-enforcement",
      category: "quota",
      priority: "P2",
      description: "Once CPLUS_API_DAILY_QUOTA is exhausted the caller gets 429 quota-exceeded with a reset time, while another IP is unaffected.",
      targets: ["local"],
      expectation: { status: [429], schema: "problem", type: "urn:cplus:problem:quota-exceeded", assertion: "POST /api/check beyond CPLUS_API_DAILY_QUOTA returns 429 quota-exceeded with Retry-After to UTC midnight; other IP unaffected" },
      assertion: "with daily quota 2: requests 1-2 are 200, request 3 is 429 quota-exceeded with Retry-After in 1..86400 s, another IP is 200",
      async run(ctx) {
        const result = await ctx.server.withLimitEnv(
          { CPLUS_API_RATE_LIMIT_REQUESTS: 100, CPLUS_API_RATE_LIMIT_WINDOW_MS: 60000, CPLUS_API_DAILY_QUOTA: 2 },
          async () => {
            const ip = "203.0.113.120";
            this.primaryRequest = checkRequest(ip);
            for (let i = 1; i <= 2; i++) {
              const response = await ctx.send(this.primaryRequest, { timeoutMs: 20000 });
              const verdict = assertResponse(response, { status: [200], schema: "check" });
              if (!verdict.ok) return { ok: false, verdict: verdict.verdict, detail: `admitted request ${i}: ${verdict.detail}`, response };
            }
            const third = await ctx.send(this.primaryRequest, { timeoutMs: 20000 });
            const verdict = assertResponse(third, { status: [429], schema: "problem", type: "urn:cplus:problem:quota-exceeded" });
            if (!verdict.ok) return { ok: false, verdict: verdict.verdict, detail: `3rd request: ${verdict.detail}`, response: third };
            const retryAfter = Number(third.headers["retry-after"]);
            if (!(retryAfter >= 1 && retryAfter <= 86400)) {
              return { ok: false, verdict: "FAIL", detail: `retry-after=${third.headers["retry-after"]} is outside 1..86400 s`, response: third };
            }
            const other = await ctx.send(checkRequest("203.0.113.121"), { timeoutMs: 20000 });
            const otherVerdict = assertResponse(other, { status: [200], schema: "check" });
            if (!otherVerdict.ok) return { ok: false, verdict: otherVerdict.verdict, detail: `other IP: ${otherVerdict.detail}`, response: other };
            return { ok: true, verdict: "PASS", detail: `2 admitted, 3rd 429 quota-exceeded (retry-after ${retryAfter} s), other IP 200`, response: third };
          },
        );
        return result;
      },
    }),
    multiStepProbe({
      id: "response-consistency-check",
      category: "response-consistency",
      priority: "P2",
      description: "Two identical /api/check requests return the same response shape and deterministic fields.",
      targets: ["local"],
      expectation: { status: [200], schema: "check", assertion: "two identical POST /api/check requests match after stripping request_id and timing" },
      assertion: "two identical POST /api/check requests return identical verdicts/diagnostics/safety/limits after stripping request_id and timing",
      async run(ctx) {
        const request = checkRequest(nextIp());
        this.primaryRequest = request;
        const one = await ctx.send(request, { timeoutMs: 20000 });
        const two = await ctx.send(request, { timeoutMs: 20000 });
        for (const [i, response] of [one, two].entries()) {
          const verdict = assertResponse(response, { status: [200], schema: "check" });
          if (!verdict.ok) return { ok: false, verdict: verdict.verdict, detail: `request ${i + 1}: ${verdict.detail}`, response };
        }
        const a = JSON.stringify(stripVolatile(one.json));
        const b = JSON.stringify(stripVolatile(two.json));
        if (a !== b) {
          const differing = Object.keys(one.json).filter((key) => JSON.stringify(one.json[key]) !== JSON.stringify(two.json[key]));
          return { ok: false, verdict: "FAIL", detail: `deterministic fields differ between identical requests: ${differing.join(", ")}`, response: two };
        }
        return { ok: true, verdict: "PASS", detail: "both responses identical once request_id and timing are stripped", response: two };
      },
    }),
    multiStepProbe({
      id: "compile-budget-exhausted-response-shape",
      category: "response-consistency",
      priority: "P0",
      severity: "high",
      description: "A compile that exhausts its budget still returns the full response shape, including timing.total_ms.",
      targets: ["local"],
      expectation: { status: [200], schema: "check", assertion: "POST /api/check on compile-budget exhaustion returns a complete check response with timing.total_ms" },
      assertion: "with CPLUS_API_COMPILE_BUDGET_MS=50, POST /api/check returns 200 with status UNKNOWN and a timing.total_ms number",
      async run(ctx) {
        const { execFile } = await import("node:child_process");
        const { writeFileSync, rmSync } = await import("node:fs");
        const { tmpdir } = await import("node:os");
        const { join } = await import("node:path");
        const { validateSchema } = await import("../lib/schemas.mjs");
        const handlerUrl = new URL("../../../../api/_lib/handler.js", import.meta.url).href;
        const executorUrl = new URL("../../../../api/_lib/executor.js", import.meta.url).href;
        const body = JSON.stringify({ source: { content: HELLO, filename: "main.cp" } });
        const script = `
          process.env.CPLUS_API_COMPILE_BUDGET_MS = "50";
          process.env.CPLUS_API_RUN_BUDGET_MS = "8000";
          const { handle } = await import(${JSON.stringify(handlerUrl)});
          const result = await handle({ method: "POST", pathname: "/api/check", headers: { "content-type": "application/json", "x-forwarded-for": "203.0.113.200" }, body: ${JSON.stringify(body)} });
          console.log(JSON.stringify({ status: result.status, headers: result.headers, body: JSON.parse(result.body) }));
          const { shutdown } = await import(${JSON.stringify(executorUrl)});
          await shutdown();
        `;
        const scriptPath = join(tmpdir(), `cplus-adv-budget-${process.pid}.mjs`);
        writeFileSync(scriptPath, script);
        const outcome = await new Promise((resolve) => {
          execFile(process.execPath, [scriptPath], { timeout: 30000, maxBuffer: 1024 * 1024 }, (error, stdout, stderr) =>
            resolve({ error, stdout, stderr }),
          );
        });
        rmSync(scriptPath, { force: true });
        if (outcome.error) {
          return { ok: false, verdict: "ERROR", detail: `budget-exhaustion child failed: ${String(outcome.stderr || outcome.error).slice(0, 200)}`, response: null, assertion: this.expectation.assertion };
        }
        const parsed = JSON.parse(outcome.stdout.trim().split("\n").pop());
        const response = { path: "/api/check", status: parsed.status, headers: parsed.headers, contentType: parsed.headers["content-type"] ?? "", text: JSON.stringify(parsed.body), json: parsed.body, latencyMs: 0, timedOut: false, error: null };
        this.primaryRequest = { method: "POST", path: "/api/check", headers: { "content-type": "application/json" }, body };
        if (parsed.status !== 200) {
          return { ok: false, verdict: "FAIL", detail: `expected 200, got ${parsed.status}: ${JSON.stringify(parsed.body).slice(0, 200)}`, response, assertion: this.expectation.assertion };
        }
        const schemaErrors = validateSchema("check", parsed.body);
        if (schemaErrors.length > 0) {
          return { ok: false, verdict: "MALFORMED_RESPONSE", detail: `schema check: ${schemaErrors.slice(0, 4).join("; ")}`, response, assertion: this.expectation.assertion };
        }
        if (parsed.body.status !== "UNKNOWN") {
          return { ok: false, verdict: "FAIL", detail: `expected status UNKNOWN on budget exhaustion, got ${parsed.body.status}`, response, assertion: this.expectation.assertion };
        }
        return { ok: true, verdict: "PASS", detail: `budget-exhausted response complete with timing.total_ms=${parsed.body.timing.total_ms}`, response };
      },
    }),
    multiStepProbe({
      id: "response-consistency-compile-artifact",
      category: "response-consistency",
      priority: "P2",
      description: "Two identical /api/compile requests produce the same module digest and byte length.",
      targets: ["local"],
      expectation: { status: [200], schema: "compile", assertion: "two identical POST /api/compile requests return the same artifact.sha256 and byte_length" },
      assertion: "two identical POST /api/compile requests return the same artifact sha256 and byte_length",
      async run(ctx) {
        const request = {
          method: "POST",
          path: "/api/compile",
          headers: { "content-type": "application/json", "x-forwarded-for": nextIp() },
          body: JSON.stringify({ source: { content: HELLO, filename: "main.cp" } }),
        };
        this.primaryRequest = request;
        const one = await ctx.send(request, { timeoutMs: 45000 });
        const two = await ctx.send(request, { timeoutMs: 45000 });
        for (const [i, response] of [one, two].entries()) {
          const verdict = assertResponse(response, { status: [200], schema: "compile" });
          if (!verdict.ok) return { ok: false, verdict: verdict.verdict, detail: `compile ${i + 1}: ${verdict.detail}`, response };
          if (response.json.status !== "PASS" || !response.json.artifact) {
            return { ok: false, verdict: "FAIL", detail: `compile ${i + 1}: status=${response.json.status} artifact=${Boolean(response.json.artifact)}`, response };
          }
        }
        const a = one.json.artifact;
        const b = two.json.artifact;
        if (a.sha256 !== b.sha256 || a.byte_length !== b.byte_length) {
          return { ok: false, verdict: "FAIL", detail: `artifact differs: ${a.sha256}/${a.byte_length} vs ${b.sha256}/${b.byte_length}`, response: two };
        }
        return { ok: true, verdict: "PASS", detail: `both compiles produced sha256=${a.sha256.slice(0, 16)}… (${a.byte_length} bytes)`, response: two };
      },
    }),
    httpProbe({
      id: "response-consistency-version-repeat",
      category: "response-consistency",
      priority: "P2",
      description: "GET /api/version is byte-for-byte stable across two calls.",
      targets: "both",
      request: getRequest("/api/version"),
      expectation: { status: [200], schema: "version" },
      timeoutMs: 20000,
      after: async (first, ctx) => {
        const second = await ctx.send(getRequest("/api/version"), { timeoutMs: 20000 });
        const verdict = assertResponse(second, { status: [200], schema: "version" });
        if (!verdict.ok) return { verdict: verdict.verdict, detail: `second call: ${verdict.detail}` };
        const a = JSON.stringify(first.json);
        const b = JSON.stringify(second.json);
        return a === b ? null : { verdict: "FAIL", detail: "GET /api/version changed between two consecutive calls" };
      },
      assertion: "GET /api/version returns identical JSON on two consecutive calls",
    }),
  ];
}
