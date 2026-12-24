#!/usr/bin/env node
// Batch driver for the local serverless API handler. Reads a JSON job list from
// stdin: [{ "id": "...", "file": "...", "action": "compile"|"run", "stdin": "" }].
// Writes [{ "id": "...", "http_status": 200, "body": { ... } }] to stdout.
import { readFileSync } from "node:fs";
import { handle } from "../../../api/_lib/handler.js";

const jobs = JSON.parse(readFileSync(0, "utf8"));
const results = [];
for (const job of jobs) {
  try {
    const content = readFileSync(job.file, "utf8");
    const body = JSON.stringify({
      source: { content, filename: "main.cp" },
      stdin: job.stdin ?? "",
    });
    const response = await handle({
      method: "POST",
      pathname: job.action === "run" ? "/api/run" : "/api/compile",
      headers: {
        "content-type": "application/json",
        "content-length": String(Buffer.byteLength(body)),
        "x-forwarded-for": "127.0.0.1",
      },
      body,
    });
    results.push({ id: job.id, http_status: response.status, body: JSON.parse(response.body) });
  } catch (error) {
    results.push({ id: job.id, http_status: 0, error: String(error && error.message ? error.message : error) });
  }
}
process.stdout.write(JSON.stringify(results), () => process.exit(0));
