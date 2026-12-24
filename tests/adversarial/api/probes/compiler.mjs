import { execFile } from "node:child_process";
import { cpSync, mkdtempSync, readFileSync, readdirSync, rmSync, symlinkSync, writeFileSync } from "node:fs";
import os from "node:os";
import path from "node:path";
import { fileURLToPath, pathToFileURL } from "node:url";
import { nextIp, httpProbe, HELLO } from "./common.mjs";

const REPO = fileURLToPath(new URL("../../../../", import.meta.url));
const BUNDLE = path.join(REPO, "website", "playground", "cplus-wasm");
// Only the 63 MB vendor tree is symlinked; every file a tamper can touch is a
// real copy, because writing through a symlink would edit the repository asset.
const SYMLINKED = new Set(["vendor"]);

function checkSource(source, id, description) {
  return httpProbe({
    id,
    category: "compiler-crash",
    priority: "P0",
    description,
    targets: ["local"],
    request: {
      method: "POST",
      path: "/api/check",
      headers: { "content-type": "application/json", "x-forwarded-for": nextIp() },
      body: JSON.stringify({ source: { content: source, filename: "main.cp" } }),
    },
    expectation: {
      status: [200],
      schema: "check",
      check: (json) => {
        if (!["PASS", "FAIL", "UNKNOWN"].includes(json.status)) return `unexpected compile status ${json.status}`;
        if (/Compiler failed/.test(json.backend_log || "")) return `compiler crashed internally: ${json.backend_log.slice(0, 120)}`;
        return null;
      },
      assertion: `${description} → 200 with a PASS/FAIL/UNKNOWN verdict, never 5xx or an internal compiler crash`,
    },
    assertion: `POST /api/check with ${id} returns 200 with a valid compile verdict`,
    timeoutMs: 30000,
  });
}

function runWasmProbe(id, description, buildBytes, assertion, options = {}) {
  const allowSuccess = options.allowSuccess === true;
  return {
    id,
    category: "wasm-malformed-artifact",
    priority: "P1",
    targets: ["local"],
    cost: "none",
    description,
    request: null,
    primaryRequest: null,
    expectation: { status: [], schema: null, assertion },
    async run() {
      const { runWasm } = await import(pathToFileURL(path.join(BUNDLE, "run-wasm.js")).href);
      const bytes = typeof buildBytes === "function" ? await buildBytes() : buildBytes;
      const result = await runWasm(bytes instanceof Uint8Array ? bytes : new Uint8Array(bytes), "", { maxOutputBytes: 4096 });
      const structured =
        result && typeof result.exitCode === "number" && typeof result.stdout === "string" && typeof result.stderr === "string" && typeof result.outputExceeded === "boolean";
      if (!structured) {
        return { ok: false, verdict: "MALFORMED_RESPONSE", detail: `runWasm returned a non-structured result: ${JSON.stringify(result).slice(0, 200)}`, assertion };
      }
      const handledError = result.exitCode !== 0 && result.stderr.startsWith("[wasm] ");
      if (!handledError && !(allowSuccess && result.exitCode === 0)) {
        return { ok: false, verdict: "FAIL", detail: `malformed wasm was not rejected: exitCode=${result.exitCode} stderr=${result.stderr.slice(0, 120)}`, assertion };
      }
      return { ok: true, verdict: "PASS", detail: `contained: exitCode=${result.exitCode}, stderr=${result.stderr.slice(0, 80)}` };
    },
  };
}

async function compiledModuleBytes() {
  const { runPipeline } = await import(pathToFileURL(path.join(BUNDLE, "pipeline.js")).href);
  const compiled = await runPipeline({ source: HELLO, action: "compile", filename: "main.cp" });
  if (!compiled.success || !compiled.wasm) throw new Error(`baseline compile failed: ${compiled.stderr}`);
  return new Uint8Array(compiled.wasm);
}

function makeTamperedBundle(tamper) {
  const dir = mkdtempSync(path.join(os.tmpdir(), "cplus-adv-bundle-"));
  for (const entry of readdirSync(BUNDLE)) {
    const source = path.join(BUNDLE, entry);
    const target = path.join(dir, entry);
    if (SYMLINKED.has(entry)) symlinkSync(source, target, "dir");
    else cpSync(source, target, { recursive: true });
  }
  tamper(dir);
  return dir;
}

function bundleProbe(id, description, tamper, assertion) {
  const frontendFile = readdirSync(BUNDLE).find((name) => /^cplus-frontend\.v\d+\.wasm$/.test(name));
  return {
    id,
    category: "wasm-malformed-artifact",
    priority: "P1",
    targets: ["local"],
    cost: "none",
    description,
    request: null,
    primaryRequest: null,
    expectation: {
      status: [],
      schema: null,
      assertion,
      check: (json) => (json.exitCode === 0 && json.structured ? null : `child exited ${json.exitCode}: ${json.stderr}`),
    },
    async run() {
      const dir = makeTamperedBundle((root) => tamper(root, frontendFile));
      const script = `
        import { pathToFileURL } from "node:url";
        const pipeline = await import(pathToFileURL(process.argv[1]).href);
        try {
          const result = await pipeline.runPipeline({ source: ${JSON.stringify(HELLO)}, action: "compile", filename: "main.cp" });
          console.log(JSON.stringify({ structured: true, success: Boolean(result && result.success), stage: result && result.stage, error: result && result.error, stderr: String((result && result.stderr) || "").slice(0, 300) }));
        } catch (error) {
          console.log(JSON.stringify({ structured: true, threw: String(error && error.message ? error.message : error).slice(0, 300) }));
        }
      `;
      const outcome = await new Promise((resolve) => {
        execFile(
          process.execPath,
          ["--input-type=module", "-e", script, path.join(dir, "pipeline.js")],
          { timeout: 45000, maxBuffer: 1024 * 1024, env: { ...process.env, NODE_OPTIONS: "" } },
          (error, stdout, stderr) => resolve({ error, stdout, stderr, code: error?.code ?? 0, killed: error?.killed ?? false, signal: error?.signal ?? null }),
        );
      });
      rmSync(dir, { recursive: true, force: true });
      let parsed = null;
      try {
        parsed = JSON.parse(outcome.stdout.trim().split("\n").pop());
      } catch {
        parsed = null;
      }
      // An embedded toolchain may finish the child with its own nonzero exit
      // code; a hang, signal, or missing structured result is the crash signal.
      const crashed = outcome.killed || Boolean(outcome.signal) || !parsed || !parsed.structured;
      const detail = crashed
        ? `child ${outcome.signal ? `signal ${outcome.signal}` : `exit ${outcome.code}`}${outcome.killed ? " (killed by timeout)" : ""}: ${(outcome.stderr || "").slice(0, 200)}`
        : `child returned a structured result (exit ${outcome.code}): success=${parsed.success} stage=${parsed.stage} threw=${parsed.threw ?? "no"}`;
      return {
        ok: !crashed,
        verdict: crashed ? (outcome.killed ? "TIMEOUT" : "FAIL") : "PASS",
        detail,
        response: { status: outcome.code, latencyMs: 0, contentType: "application/json", text: outcome.stdout, headers: {} },
        assertion,
      };
    },
  };
}

export function compilerProbes() {
  return [
    checkSource("int main(void){return 0;}\n", "compiler-baseline-minimal", "Baseline tiny program compiles to a verdict."),
    checkSource(`int main(void){return ${"(".repeat(4000)}0${")".repeat(4000)};}\n`, "compiler-deep-parens", "4,000 nested parentheses do not crash the compiler."),
    checkSource(`int main(void){${"{".repeat(2000)}return 0;${"}".repeat(2000)}}\n`, "compiler-deep-blocks", "2,000 nested blocks do not crash the compiler."),
    checkSource(`int main(void){int ${"a".repeat(100000)} = 0; return 0;}\n`, "compiler-huge-identifier", "A 100,000-character identifier is handled without a crash."),
    checkSource('int main(void){const char *s = "unterminated;\nreturn 0;}\n', "compiler-unterminated-string", "An unterminated string literal returns a compile verdict."),
    checkSource("int main(void){return 0;}\n/* unterminated comment\n", "compiler-unterminated-comment", "An unterminated block comment returns a compile verdict."),
    checkSource("int main(void){return 0;}\u0000\n", "compiler-nul-in-source", "A NUL byte inside the source is handled without a crash."),
    checkSource('int main(void){const char *s = "\\ud800"; return 0;}\n', "compiler-lone-surrogate", "A lone surrogate in a string literal is handled without a crash."),
    checkSource(`${"int x = 1;\n".repeat(12000)}int main(void){return 0;}\n`, "compiler-many-declarations", "12,000 top-level declarations are bounded by the compile budget, not a crash."),
    checkSource("int main(void){\u0001\u0002\u0003\u0004\u0005\u0006\u0007\u0008;return 0;}\n", "compiler-control-chars", "Control characters in the source return a compile verdict."),
    checkSource('#include <definitely-not-a-real-header.h>\nint main(void){return 0;}\n', "compiler-missing-include", "A missing include is a compile diagnostic, not a crash."),
    checkSource("#define A A A A\n#define B A A A A\n#define C B B B B\nint main(void){return 0;}\n", "compiler-macro-bomb", "A small macro expansion bomb is bounded without a crash."),
    checkSource(`int main(void){return 0;}\n//${"a".repeat(1024 * 1024 - 60)}`, "compiler-1mib-source-comment", "A 1 MiB source reaches the compiler and returns a bounded verdict."),
    checkSource('int main(void){return 0;}\n', "compiler-baseline-repeats", "A repeat of the baseline program is deterministic and bounded."),
    {
      id: "compiler-worker-recovers-after-deep-blocks",
      category: "compiler-crash",
      priority: "P0",
      targets: ["local"],
      cost: "quota",
      description: "A source that crashes the lowering frontend must not poison the warm compiler worker for the next request.",
      request: null,
      primaryRequest: null,
      expectation: {
        status: [200],
        schema: "check",
        assertion: "after a 2,000-deep block source, a valid hello-world check still returns PASS on the same warm instance",
      },
      async run(ctx) {
        const deep = {
          method: "POST",
          path: "/api/check",
          headers: { "content-type": "application/json", "x-forwarded-for": nextIp() },
          body: JSON.stringify({ source: { content: `int main(void){${"{".repeat(2000)}return 0;${"}".repeat(2000)}}\n`, filename: "main.cp" } }),
        };
        const healthy = {
          method: "POST",
          path: "/api/check",
          headers: { "content-type": "application/json", "x-forwarded-for": nextIp() },
          body: JSON.stringify({ source: { content: 'int main(void){return 0;}\n', filename: "main.cp" } }),
        };
        this.primaryRequest = healthy;
        this.expectation.assertion = "after a source crashes the lowering frontend, the next valid POST /api/check returns 200 PASS on the same warm instance";
        await ctx.send(deep, { timeoutMs: 30000 });
        const response = await ctx.send(healthy, { timeoutMs: 30000 });
        const { assertResponse } = await import("../lib/harness.mjs");
        const verdict = assertResponse(response, { status: [200], schema: "check" });
        if (!verdict.ok) return { ok: false, verdict: verdict.verdict, detail: verdict.detail, response, assertion: this.expectation.assertion };
        if (response.json.status !== "PASS") {
          return {
            ok: false,
            verdict: "FAIL",
            detail: `valid program returned compile ${response.json.status} after the warm worker was hit by a crashing source: ${(response.json.backend_log || "").slice(0, 120)}`,
            response,
            assertion: this.expectation.assertion,
          };
        }
        return { ok: true, verdict: "PASS", detail: "hello-world PASSes on the same warm worker after the crashing source", response };
      },
    },

    runWasmProbe("wasm-empty-bytes", "An empty byte array is rejected as an unreadable wasm module.", new Uint8Array(0), "runWasm(empty) returns a structured stderr diagnostic, never throws"),
    runWasmProbe(
      "wasm-wrong-magic-signature",
      "A module with the wrong magic number is rejected cleanly.",
      new Uint8Array([0x01, 0x61, 0x73, 0x6d, 0x01, 0x00, 0x00, 0x00]),
      "runWasm(<wrong magic>) returns exitCode 1 with a [wasm] diagnostic",
    ),
    runWasmProbe(
      "wasm-wrong-version",
      "A module declaring WebAssembly version 2 is rejected cleanly.",
      new Uint8Array([0x00, 0x61, 0x73, 0x6d, 0x02, 0x00, 0x00, 0x00]),
      "runWasm(<version 2 header>) returns exitCode 1 with a [wasm] diagnostic",
    ),
    runWasmProbe(
      "wasm-truncated-header",
      "A 4-byte prefix of the magic is rejected.",
      new Uint8Array([0x00, 0x61, 0x73, 0x6d]),
      "runWasm(4 bytes) returns exitCode 1 with a [wasm] diagnostic",
    ),
    runWasmProbe(
      "wasm-truncated-module",
      "A real compiled module cut in half is rejected without crashing.",
      async () => {
        const bytes = await compiledModuleBytes();
        return bytes.slice(0, Math.floor(bytes.length / 2));
      },
      "runWasm(half of a valid module) returns exitCode 1 with a [wasm] diagnostic",
    ),
    runWasmProbe(
      "wasm-trailing-junk",
      "Appending junk to a valid module does not crash or hang the runner.",
      async () => {
        const bytes = await compiledModuleBytes();
        const out = new Uint8Array(bytes.length + 64);
        out.set(bytes);
        out.fill(0xff, bytes.length);
        return out;
      },
      "runWasm(valid module + trailing junk) returns a structured result without crashing",
      { allowSuccess: true },
    ),
    runWasmProbe(
      "wasm-tampered-code",
      "Flipping bytes inside a compiled module is contained by the runner.",
      async () => {
        const bytes = await compiledModuleBytes();
        const mutated = bytes.slice();
        for (let i = Math.floor(mutated.length * 0.6); i < Math.floor(mutated.length * 0.6) + 8; i++) mutated[i] ^= 0xff;
        return mutated;
      },
      "runWasm(tampered module) returns a structured result without crashing or hanging",
      { allowSuccess: true },
    ),
    bundleProbe(
      "bundle-frontend-truncated",
      "A truncated lowering-frontend wasm fails the compile pipeline cleanly.",
      (root, frontendFile) => {
        const file = path.join(root, frontendFile);
        const bytes = readFileSync(file);
        writeFileSync(file, bytes.subarray(0, Math.floor(bytes.length / 2)));
      },
      "runPipeline with a half-truncated cplus-frontend wasm returns a structured failure, no crash or hang",
    ),
    bundleProbe(
      "bundle-frontend-wrong-magic",
      "A lowering-frontend wasm with the wrong magic fails cleanly.",
      (root, frontendFile) => {
        const file = path.join(root, frontendFile);
        const bytes = Buffer.from(readFileSync(file));
        bytes[0] = 0x01;
        bytes[1] = 0x00;
        writeFileSync(file, bytes);
      },
      "runPipeline with a wrong-magic cplus-frontend wasm returns a structured failure, no crash or hang",
    ),
    bundleProbe(
      "bundle-frontend-empty",
      "A zero-byte lowering-frontend wasm fails cleanly.",
      (root, frontendFile) => writeFileSync(path.join(root, frontendFile), ""),
      "runPipeline with a 0-byte cplus-frontend wasm returns a structured failure, no crash or hang",
    ),
    bundleProbe(
      "bundle-runtime-truncated",
      "A truncated runtime object fails the link stage cleanly.",
      (root) => writeFileSync(path.join(root, "cplus-runtime.wasmobj"), "garbage-not-a-wasm-object"),
      "runPipeline with a corrupted cplus-runtime.wasmobj returns a structured failure, no crash or hang",
    ),
    bundleProbe(
      "bundle-sysroot-truncated",
      "A truncated sysroot archive fails cleanly instead of hanging.",
      (root) => writeFileSync(path.join(root, "sysroot.tar"), "not-a-tar"),
      "runPipeline with a corrupted sysroot.tar returns a structured failure, no crash or hang",
    ),
  ];
}
