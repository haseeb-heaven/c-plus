import { assertResponse } from "../lib/harness.mjs";
import { schemaFor } from "../lib/schemas.mjs";

export const HELLO = '#include <stdio.h>\nint main(void){printf("hello\\n");return 0;}\n';
export const SUM = '#include <stdio.h>\nint main(void){int a=0,b=0;scanf("%d %d",&a,&b);printf("sum=%d\\n",a+b);return 0;}\n';
/** Fails in the lowering frontend before Clang runs, so it is the cheap way to exercise the HTTP/validation path. */
export const BOUNDS = "int main(void){int a[4]={0};return a[5];}\n";
export const EMITS_42 = '#include <stdio.h>\nint main(void){printf("%d\\n",42);return 0;}\n';

let ipSequence = 0;
export function nextIp() {
  ipSequence += 1;
  return `198.51.100.${(ipSequence % 200) + 20}`;
}

export function jsonBody(value, headers = {}) {
  return { body: JSON.stringify(value), headers: { "content-type": "application/json", ...headers } };
}

export function postRequest(path, body, extraHeaders = {}) {
  return {
    method: "POST",
    path,
    headers: { "content-type": "application/json", "x-forwarded-for": nextIp(), ...extraHeaders },
    body: typeof body === "string" || Buffer.isBuffer(body) ? body : JSON.stringify(body),
  };
}

export function getRequest(path, extraHeaders = {}) {
  return { method: "GET", path, headers: { ...extraHeaders } };
}

/**
 * A declared single-request HTTP probe. `expectation` drives `assertResponse`;
 * `after` can add a response-body assertion.
 */
export function httpProbe({ id, category, priority, description, targets = ["local"], cost = "request", request, expectation, timeoutMs = 60000, after, assertion, severity = null }) {
  const resolved = { ...expectation, assertion: assertion ?? expectation.assertion };
  return {
    id,
    category,
    priority,
    severity,
    description,
    targets,
    cost: (request.method ?? "GET").toUpperCase() === "POST" && ["/api/check", "/api/compile", "/api/run"].includes(request.path) ? "quota" : "none",
    request,
    primaryRequest: request,
    expectation: {
      status: resolved.status,
      schema: resolved.schema !== undefined ? resolved.schema : resolved.status.includes(200) ? schemaFor(request.path) : "problem",
      type: resolved.type,
      assertion: resolved.assertion,
    },
    async run(ctx) {
      const response = await ctx.send(request, { timeoutMs });
      const verdict = assertResponse(response, resolved);
      if (!verdict.ok) {
        return { ok: false, verdict: verdict.verdict, detail: verdict.detail, response, schemaErrors: verdict.schemaErrors, assertion: resolved.assertion ?? verdict.detail };
      }
      if (after) {
        const problem = await after(response, ctx);
        if (problem) {
          const detail = typeof problem === "string" ? problem : problem.detail;
          return { ok: false, verdict: problem.verdict ?? "FAIL", detail, response, assertion: problem.assertion ?? resolved.assertion ?? detail };
        }
      }
      return { ok: true, verdict: "PASS", detail: verdict.detail, response };
    },
  };
}

export function schemaStatus(status) {
  return status === 200 ? ["PASS", "FAIL", "UNKNOWN"] : [status];
}
