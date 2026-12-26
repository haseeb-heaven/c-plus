import { createHash } from "node:crypto";
import { assertResponse } from "../lib/harness.mjs";
import { HELLO, nextIp } from "./common.mjs";

const sleep = (ms) => new Promise((resolve) => setTimeout(resolve, ms));

function compileRequest(ip, body) {
  return {
    method: "POST",
    path: "/api/compile",
    headers: { "content-type": "application/json", "x-forwarded-for": ip },
    body: JSON.stringify(body),
  };
}

function getArtifactRequest(path, ip) {
  return { method: "GET", path, headers: { "x-forwarded-for": ip } };
}

function probe({ id, priority, description, assertion, expectation, run }) {
  return {
    id,
    category: "artifacts",
    priority,
    description,
    targets: ["local"],
    cost: "quota",
    request: null,
    primaryRequest: null,
    expectation: { status: [200], schema: null, assertion, ...expectation },
    assertion,
    async run(ctx) {
      return run.call(this, ctx);
    },
  };
}

export function artifactProbes() {
  return [
    probe({
      id: "artifact-inline-opt-in-retrieval",
      priority: "P0",
      description: "inline_artifact: true returns the exact wasm bytes, which load as a real wasm module, and retrieval returns the identical bytes.",
      assertion: "POST /api/compile with inline_artifact true returns base64 bytes whose sha256 matches and that validate as wasm; GET artifact.url returns the same bytes",
      expectation: { status: [200], schema: "compile" },
      async run(ctx) {
        const ip = nextIp();
        const request = compileRequest(ip, { source: { content: HELLO, filename: "main.cp" }, inline_artifact: true });
        this.primaryRequest = request;
        const response = await ctx.send(request, { timeoutMs: 45000 });
        const verdict = assertResponse(response, { status: [200], schema: "compile" });
        if (!verdict.ok) return { ok: false, verdict: verdict.verdict, detail: verdict.detail, response };
        const artifact = response.json.artifact;
        if (!artifact || typeof artifact.inline_base64 !== "string") {
          return { ok: false, verdict: "FAIL", detail: "opt-in response did not carry inline_base64", response };
        }
        const bytes = Buffer.from(artifact.inline_base64, "base64");
        if (bytes.length !== artifact.byte_length) return { ok: false, verdict: "FAIL", detail: "inline byte_length mismatch", response };
        if (createHash("sha256").update(bytes).digest("hex") !== artifact.sha256) {
          return { ok: false, verdict: "FAIL", detail: "inline sha256 mismatch", response };
        }
        try {
          if (!WebAssembly.validate(bytes) || !(new WebAssembly.Module(bytes) instanceof WebAssembly.Module)) {
            return { ok: false, verdict: "FAIL", detail: "inline bytes are not a loadable wasm module", response };
          }
        } catch (error) {
          return { ok: false, verdict: "FAIL", detail: `inline bytes failed to load as wasm: ${error.message}`, response };
        }
        const fetched = await ctx.send(getArtifactRequest(artifact.url, ip), { timeoutMs: 10000 });
        if (fetched.status !== 200) return { ok: false, verdict: "FAIL", detail: `retrieval returned ${fetched.status}`, response: fetched };
        const retrieved = fetched.raw ?? Buffer.from(fetched.text, "utf8");
        if (!retrieved.equals(bytes)) return { ok: false, verdict: "FAIL", detail: "retrieved bytes differ from the inline bytes", response: fetched };
        return { ok: true, verdict: "PASS", detail: `inline and retrieved bytes identical (${bytes.length} B, sha256 ${artifact.sha256.slice(0, 12)}…)`, response };
      },
    }),
    probe({
      id: "artifact-caller-binding-404",
      priority: "P0",
      description: "An artifact id is bound to its caller: another identity gets 404 artifact-not-found, never the bytes.",
      assertion: "GET /api/artifacts/<id> is 200 for the compiling caller and 404 artifact-not-found for another caller, an unknown id and a malformed id",
      expectation: { status: [200], schema: "compile" },
      async run(ctx) {
        const owner = nextIp();
        const stranger = nextIp();
        const request = compileRequest(owner, { source: { content: HELLO, filename: "main.cp" } });
        this.primaryRequest = request;
        const compiled = await ctx.send(request, { timeoutMs: 45000 });
        const verdict = assertResponse(compiled, { status: [200], schema: "compile" });
        if (!verdict.ok) return { ok: false, verdict: verdict.verdict, detail: verdict.detail, response: compiled };
        const artifact = compiled.json.artifact;
        if (!artifact?.artifact_id) return { ok: false, verdict: "FAIL", detail: "compile response issued no artifact_id", response: compiled };
        if ((await ctx.send(getArtifactRequest(artifact.url, owner), { timeoutMs: 10000 })).status !== 200) {
          return { ok: false, verdict: "FAIL", detail: "owner could not retrieve its own artifact", response: compiled };
        }
        for (const [label, path, ip] of [
          ["other caller", artifact.url, stranger],
          ["unknown id", "/api/artifacts/00000000000000000000000000000000", owner],
          ["malformed id", "/api/artifacts/not-an-id", owner],
        ]) {
          const denied = await ctx.send(getArtifactRequest(path, ip), { timeoutMs: 10000 });
          const check = assertResponse(denied, { status: [404], schema: "problem", type: "urn:cplus:problem:artifact-not-found" });
          if (!check.ok) return { ok: false, verdict: check.verdict, detail: `${label}: ${check.detail}`, response: denied };
        }
        return { ok: true, verdict: "PASS", detail: "owner 200; other caller, unknown and malformed ids all 404 artifact-not-found", response: compiled };
      },
    }),
    probe({
      id: "artifact-inline-oversize-reports-reason",
      priority: "P1",
      description: "When the module exceeds the inline limit the bytes are omitted with a reason and the real byte_length, never truncated.",
      assertion: "with CPLUS_API_INLINE_ARTIFACT_BYTES=512, opt-in returns inline_base64 null, inline_omitted_reason, inline_limit_bytes 512 and an intact retrieval handle",
      expectation: { status: [200], schema: "compile" },
      async run(ctx) {
        return ctx.server.withLimitEnv({ CPLUS_API_INLINE_ARTIFACT_BYTES: 512 }, async () => {
          const ip = nextIp();
          const request = compileRequest(ip, { source: { content: HELLO, filename: "main.cp" }, inline_artifact: true });
          this.primaryRequest = request;
          const response = await ctx.send(request, { timeoutMs: 45000 });
          const verdict = assertResponse(response, { status: [200], schema: "compile" });
          if (!verdict.ok) return { ok: false, verdict: verdict.verdict, detail: verdict.detail, response };
          const artifact = response.json.artifact;
          if (!artifact) return { ok: false, verdict: "FAIL", detail: "no artifact metadata", response };
          if (artifact.byte_length <= 512) return { ok: false, verdict: "FAIL", detail: `module smaller than the test inline limit (${artifact.byte_length} B)`, response };
          if (artifact.inline_base64 !== null) return { ok: false, verdict: "FAIL", detail: "oversized inline bytes were not omitted", response };
          if (artifact.inline_omitted_reason !== "artifact_exceeds_inline_limit" || artifact.inline_limit_bytes !== 512) {
            return { ok: false, verdict: "FAIL", detail: `omission reason/limit missing: ${artifact.inline_omitted_reason}/${artifact.inline_limit_bytes}`, response };
          }
          if (artifact.inline_truncated !== false) return { ok: false, verdict: "FAIL", detail: "inline_truncated must stay false (no truncation)", response };
          const fetched = await ctx.send(getArtifactRequest(artifact.url, ip), { timeoutMs: 10000 });
          if (fetched.status !== 200) return { ok: false, verdict: "FAIL", detail: `retrieval of the full module returned ${fetched.status}`, response: fetched };
          const bytes = fetched.raw ?? Buffer.from(fetched.text, "utf8");
          if (bytes.length !== artifact.byte_length || createHash("sha256").update(bytes).digest("hex") !== artifact.sha256) {
            return { ok: false, verdict: "FAIL", detail: "retrieved module does not match the reported byte_length/sha256", response: fetched };
          }
          return { ok: true, verdict: "PASS", detail: `inline omitted with reason; full ${artifact.byte_length} B retrievable and hash-matching`, response };
        });
      },
    }),
    probe({
      id: "artifact-expired-ttl-404",
      priority: "P1",
      description: "An artifact past its TTL returns 404 artifact-not-found.",
      assertion: "with CPLUS_API_ARTIFACT_TTL_SECONDS=1, retrieval is 200 immediately and 404 after 1.1 s",
      expectation: { status: [200], schema: "compile" },
      async run(ctx) {
        return ctx.server.withLimitEnv({ CPLUS_API_ARTIFACT_TTL_SECONDS: 1 }, async () => {
          const ip = nextIp();
          const request = compileRequest(ip, { source: { content: HELLO, filename: "main.cp" } });
          this.primaryRequest = request;
          const response = await ctx.send(request, { timeoutMs: 45000 });
          const verdict = assertResponse(response, { status: [200], schema: "compile" });
          if (!verdict.ok) return { ok: false, verdict: verdict.verdict, detail: verdict.detail, response };
          const artifact = response.json.artifact;
          if (!artifact?.url) return { ok: false, verdict: "FAIL", detail: "no retrieval url issued", response };
          const fresh = await ctx.send(getArtifactRequest(artifact.url, ip), { timeoutMs: 10000 });
          if (fresh.status !== 200) return { ok: false, verdict: "FAIL", detail: `fresh artifact returned ${fresh.status}`, response: fresh };
          await sleep(1100);
          const expired = await ctx.send(getArtifactRequest(artifact.url, ip), { timeoutMs: 10000 });
          const check = assertResponse(expired, { status: [404], schema: "problem", type: "urn:cplus:problem:artifact-not-found" });
          if (!check.ok) return { ok: false, verdict: check.verdict, detail: `expired: ${check.detail}`, response: expired };
          return { ok: true, verdict: "PASS", detail: "artifact retrievable before TTL and 404 artifact-not-found after it", response: expired };
        });
      },
    }),
  ];
}
