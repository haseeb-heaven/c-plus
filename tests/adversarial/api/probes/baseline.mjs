import { createHash } from "node:crypto";
import { httpProbe, getRequest, postRequest, HELLO, SUM } from "./common.mjs";

export function baselineProbes() {
  return [
    httpProbe({
      id: "contract-landing-page",
      category: "contract",
      priority: "P0",
      targets: "both",
      description: "The root serves the landing page listing every endpoint.",
      request: getRequest("/"),
      expectation: {
        status: [200],
        schema: null,
        check: (json, response) =>
          response.contentType.includes("text/html") && ["/api/version", "/api/health", "/api/check", "/api/compile", "/api/run"].every((p) => response.text.includes(p))
            ? null
            : `landing page missing endpoints or wrong content-type (${response.contentType})`,
      },
      assertion: "GET / returns 200 text/html listing /api/version, /api/health, /api/check, /api/compile and /api/run",
    }),
    httpProbe({
      id: "contract-version",
      category: "contract",
      priority: "P0",
      targets: "both",
      description: "GET /api/version reports the documented limits, sandbox and quotas.",
      request: getRequest("/api/version"),
      expectation: {
        status: [200],
        schema: "version",
        check: (json) =>
          json.limits.source_bytes === 1024 * 1024 &&
          json.limits.max_body_bytes === 1024 * 1024 + 256 * 1024 &&
          json.limits.output_bytes === 64 * 1024 &&
          json.rate_limit.requests === 10 &&
          json.rate_limit.window_seconds === 60 &&
          json.quota.requests_per_day === 100 &&
          json.capabilities.execution.sandbox.network === "denied" &&
          json.capabilities.execution.sandbox.filesystem === "wasi_in_memory"
            ? null
            : `documented limits/sandbox do not match: source=${json.limits.source_bytes} body=${json.limits.max_body_bytes} rate=${json.rate_limit.requests}/${json.rate_limit.window_seconds}s quota=${json.quota.requests_per_day} net=${json.capabilities.execution.sandbox.network} fs=${json.capabilities.execution.sandbox.filesystem}`,
      },
      assertion: "GET /api/version reports 1 MiB source, 1.25 MiB body, 64 KiB output, 10/60 s rate limit, 100/day quota, network denied and in-memory filesystem",
    }),
    httpProbe({
      id: "contract-health",
      category: "contract",
      priority: "P0",
      targets: "both",
      description: "GET /api/health reports every bundled asset present and the execution sandbox ok.",
      request: getRequest("/api/health"),
      expectation: {
        status: [200],
        schema: "health",
        check: (json) => {
          if (json.status !== "ok") return `health status ${json.status}`;
          const bad = json.checks.filter((c) => c.status !== "ok");
          if (bad.length > 0) return `degraded checks: ${bad.map((c) => c.name).join(", ")}`;
          const names = json.checks.map((c) => c.name);
          if (!names.includes("asset:vendor/browsercc/clang.wasm") || !names.includes("execution_sandbox")) {
            return `health check list missing expected entries: ${names.join(", ")}`;
          }
          return null;
        },
      },
      assertion: "GET /api/health returns status ok with every asset and execution_sandbox check ok",
    }),
    httpProbe({
      id: "baseline-check-hello",
      category: "contract",
      priority: "P0",
      description: "POST /api/check compiles a known-good program to PASS.",
      targets: "both",
      request: postRequest("/api/check", { source: { content: HELLO, filename: "main.cp" } }),
      expectation: {
        status: [200],
        schema: "check",
        check: (json) => (json.status === "PASS" && json.diagnostics.length === 0 && json.safety.memory_safety_checked === false ? null : `status=${json.status} diagnostics=${json.diagnostics.length} memory_safety_checked=${json.safety?.memory_safety_checked}`),
      },
      assertion: "POST /api/check with hello-world returns 200 PASS with no diagnostics and memory_safety_checked=false",
      timeoutMs: 60000,
    }),
    (() => {
      const request = postRequest("/api/compile", { source: { content: HELLO, filename: "main.cp" } });
      return httpProbe({
        id: "baseline-compile-artifact",
        category: "contract",
        priority: "P0",
        description: "POST /api/compile returns artifact metadata without inline bytes by default, and the issued id retrieves the exact bytes.",
        targets: ["local"],
        request,
        expectation: {
          status: [200],
          schema: "compile",
          check: (json) => {
            if (json.status !== "PASS" || !json.artifact) return `status=${json.status} artifact=${Boolean(json.artifact)}`;
            const artifact = json.artifact;
            if ("inline_base64" in artifact) return "default compile response must not carry inline_base64";
            if (!/^[0-9a-f]{64}$/.test(artifact.sha256)) return "artifact sha256 is malformed";
            if (!(artifact.byte_length > 0)) return "artifact byte_length is not positive";
            if (!/^[0-9a-f]{32}$/.test(artifact.artifact_id ?? "")) return "default compile response must issue an artifact_id";
            if (artifact.url !== `/api/artifacts/${artifact.artifact_id}`) return "artifact.url does not match artifact_id";
            if (!(Date.parse(artifact.expires_at) > Date.now())) return "artifact expires_at is not in the future";
            return null;
          },
        },
        after: async (response, ctx) => {
          const artifact = response.json.artifact;
          const fetched = await ctx.send(
            { method: "GET", path: artifact.url, headers: { "x-forwarded-for": request.headers["x-forwarded-for"] } },
            { timeoutMs: 10000 },
          );
          if (fetched.status !== 200) return { verdict: "FAIL", detail: `GET ${artifact.url} returned ${fetched.status}: ${fetched.text.slice(0, 160)}` };
          if (!String(fetched.contentType).startsWith("application/wasm")) return { verdict: "FAIL", detail: `artifact content-type is ${fetched.contentType}` };
          const bytes = fetched.raw ?? Buffer.from(fetched.text, "utf8");
          if (bytes.length !== artifact.byte_length) return { verdict: "FAIL", detail: "retrieved bytes length does not match byte_length" };
          if (createHash("sha256").update(bytes).digest("hex") !== artifact.sha256) {
            return { verdict: "FAIL", detail: "retrieved bytes do not match artifact sha256" };
          }
          if (fetched.headers["x-artifact-sha256"] !== artifact.sha256) return { verdict: "FAIL", detail: "x-artifact-sha256 header does not match" };
          return null;
        },
        assertion: "POST /api/compile returns metadata only with a caller-bound artifact id whose retrieval returns bytes matching byte_length and sha256",
        timeoutMs: 45000,
      });
    })(),
    httpProbe({
      id: "baseline-run-sum",
      category: "contract",
      priority: "P0",
      description: "POST /api/run compiles, executes with stdin and returns the program's stdout.",
      targets: "both",
      request: postRequest("/api/run", { source: { content: SUM, filename: "main.cp" }, stdin: "21 21\n" }),
      expectation: {
        status: [200],
        schema: "run",
        check: (json) =>
          json.compile.status === "PASS" && json.execution.status === "EXITED" && json.execution.exit_code === 0 && json.execution.stdout === "sum=42\n"
            ? null
            : `compile=${json.compile.status} execution=${json.execution.status} exit=${json.execution.exit_code} stdout=${JSON.stringify(json.execution.stdout)}`,
      },
      assertion: "POST /api/run with stdin '21 21' returns EXITED 0 and stdout 'sum=42\\n'",
      timeoutMs: 60000,
    }),
    httpProbe({
      id: "baseline-run-failed-compile-not-executed",
      category: "contract",
      priority: "P0",
      description: "A program that fails to compile is never executed.",
      targets: ["local"],
      request: postRequest("/api/run", { source: { content: "int main(void){int a[4]={0};return a[5];}\n" } }),
      expectation: {
        status: [200],
        schema: "run",
        check: (json) => (json.compile.status === "FAIL" && json.execution.status === "NOT_RUN" && json.execution.stdout === "" ? null : `compile=${json.compile.status} execution=${json.execution.status} stdout=${JSON.stringify(json.execution.stdout)}`),
      },
      assertion: "POST /api/run with a bounds-violating program returns compile FAIL and execution NOT_RUN with empty stdout",
      timeoutMs: 30000,
    }),
  ];
}
