#!/usr/bin/env node
// Run one source file through the exact handler the hosted serverless API uses
// (api/_lib/handler.js) with the local WebAssembly bundle. Production and this
// script share the handler and bundle, so a result here is a local reproduction
// of the WASM backend without spending the hosted daily quota.
import { readFileSync } from "node:fs";
import { handle } from "../../../api/_lib/handler.js";

const [file, action = "compile", stdin = ""] = process.argv.slice(2);
if (!file) {
  console.error("usage: wasm_api.mjs <source.cp> [compile|run] [stdin]");
  process.exit(2);
}
const content = readFileSync(file, "utf8");
const body = JSON.stringify({
  source: { content, filename: "main.cp" },
  stdin,
});
const pathname = action === "run" ? "/api/run" : "/api/compile";
const response = await handle({
  method: "POST",
  pathname,
  headers: {
    "content-type": "application/json",
    "content-length": String(Buffer.byteLength(body)),
    "x-forwarded-for": "127.0.0.1",
  },
  body,
});
process.stdout.write(response.body, () => process.exit(0));
