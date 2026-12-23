import assert from "node:assert/strict";
import { test } from "node:test";
import { parseDiagnostics } from "../src/diagnostics.js";
import { classify } from "../src/pipeline.js";

const FRONTEND_FAIL = [
  "main.cp:4:12: error: [CPLUS-SAFE-BOUNDS] constant array index 5 is out of bounds for array of size 4",
  "  int a[4]; a[5] = 1;",
  "             ^~",
  "help: use a static assertion or reduce the index",
  "",
].join("\n");

const BACKEND_FAIL = "artifact.lowered.c:9:5: error: use of undeclared identifier 'foo'\n";

const DRIVER_UNSUPPORTED =
  "error: sanitizer 'memory' is not supported by the selected backend (/usr/bin/clang); detected by a compile-and-run probe\n";

test("front-end diagnostic keeps its category code and location", () => {
  const parsed = parseDiagnostics(FRONTEND_FAIL);
  assert.equal(parsed.hadError, true);
  assert.equal(parsed.diagnostics.length, 1);
  const [diagnostic] = parsed.diagnostics;
  assert.equal(diagnostic.severity, "error");
  assert.equal(diagnostic.code, "CPLUS-SAFE-BOUNDS");
  assert.equal(diagnostic.origin, "cplus_frontend");
  assert.equal(diagnostic.file, "main.cp");
  assert.equal(diagnostic.line, 4);
  assert.equal(diagnostic.column, 12);
  assert.equal(diagnostic.message, "constant array index 5 is out of bounds for array of size 4");
  assert.equal(diagnostic.help, "use a static assertion or reduce the index");
});

test("backend diagnostic has no category code and is attributed to the backend", () => {
  const parsed = parseDiagnostics(BACKEND_FAIL);
  const [diagnostic] = parsed.diagnostics;
  assert.equal(diagnostic.code, null);
  assert.equal(diagnostic.origin, "backend");
  assert.equal(diagnostic.file, "artifact.lowered.c");
  assert.equal(diagnostic.line, 9);
});

test("notes attach to the preceding diagnostic", () => {
  const parsed = parseDiagnostics(FRONTEND_FAIL + "main.cp:1:5: note: declared here\n");
  assert.equal(parsed.diagnostics.length, 1);
  assert.equal(parsed.diagnostics[0].notes.length, 1);
  assert.equal(parsed.diagnostics[0].notes[0].severity, "note");
});

test("driver refusal is UNSUPPORTED, not FAIL", () => {
  const parsed = parseDiagnostics(DRIVER_UNSUPPORTED);
  const run = { code: 1, signal: null, timedOut: false, aborted: false, stderr: DRIVER_UNSUPPORTED };
  const outcome = classify(run, parsed);
  assert.equal(outcome.status, "UNSUPPORTED");
  assert.equal(outcome.reason, "sanitizer_unavailable_on_host");
});

test("a program with located errors is FAIL", () => {
  const parsed = parseDiagnostics(FRONTEND_FAIL);
  const run = { code: 1, signal: null, timedOut: false, aborted: false, stderr: FRONTEND_FAIL };
  assert.equal(classify(run, parsed).status, "FAIL");
});

test("a clean run is PASS and a timeout is never FAIL", () => {
  const clean = parseDiagnostics("");
  assert.equal(classify({ code: 0, signal: null, timedOut: false, aborted: false, stderr: "" }, clean).status, "PASS");

  const timedOut = classify({ code: null, signal: "SIGKILL", timedOut: true, aborted: false, stderr: "" }, clean);
  assert.equal(timedOut.status, "UNKNOWN");
  assert.equal(timedOut.reason, "analysis_budget_exhausted");

  const crashed = classify({ code: null, signal: "SIGSEGV", timedOut: false, aborted: false, stderr: "" }, clean);
  assert.equal(crashed.status, "UNKNOWN");
  assert.equal(crashed.reason, "analyzer_crashed");
});

test("driver I/O failure is infrastructure, not a verdict", () => {
  const text = "error: cannot create a unique temporary source file\n";
  const parsed = parseDiagnostics(text);
  const outcome = classify({ code: 1, signal: null, timedOut: false, aborted: false, stderr: text }, parsed);
  assert.equal(outcome.status, "INFRASTRUCTURE");
});

test("a driver disclosure without a line number becomes a structured note", () => {
  const text =
    "ok.cp: note: [CPLUS-LEGACY] STRICT mode has no effect with --legacy-c: C+ safety analysis is disabled\n";
  const parsed = parseDiagnostics(text);
  assert.equal(parsed.hadError, false);
  assert.equal(parsed.diagnostics.length, 1);
  const [note] = parsed.diagnostics;
  assert.equal(note.severity, "note");
  assert.equal(note.code, "CPLUS-LEGACY");
  assert.equal(note.file, "ok.cp");
  assert.equal(note.line, null);
});

test("a missing input file is infrastructure, not a program verdict", () => {
  const text = "error: cannot read 'nosuch.c': No such file or directory\n";
  const parsed = parseDiagnostics(text);
  const outcome = classify({ code: 1, signal: null, timedOut: false, aborted: false, stderr: text }, parsed);
  assert.equal(outcome.status, "INFRASTRUCTURE");
});
