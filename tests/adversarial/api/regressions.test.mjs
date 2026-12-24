/*
 * Replays every recorded regression fixture.
 *
 * A fixture is written by `tests/adversarial/api/run.mjs` whenever a probe
 * fails: the exact request and the assertion it violated. This test runs the
 * fixtures against a local staging instance (the same handler code production
 * runs, so no production quota is spent) and asserts the recorded contract, so
 * a fixed defect turns the failing test green.
 *
 *   node --test tests/adversarial/api/regressions.test.mjs
 */
import { test, before, after } from "node:test";
import assert from "node:assert/strict";
import path from "node:path";
import { fileURLToPath } from "node:url";
import { startLocalServer } from "./lib/local-server.mjs";
import { listRegressions, assertResponse } from "./lib/harness.mjs";
import { findProbe } from "./probes/index.mjs";

const HERE = path.dirname(fileURLToPath(import.meta.url));
const REGRESSION_DIR = path.join(HERE, "regressions");

let server;
before(async () => {
  server = await startLocalServer();
});
after(async () => {
  if (server) await server.close();
});

const fixtures = listRegressions(REGRESSION_DIR);

test("regression fixtures are present", () => {
  assert.ok(Array.isArray(fixtures));
  assert.ok(server.baseUrl.startsWith("http://127.0.0.1:"));
});

for (const { name, fixture } of fixtures) {
  test(`${fixture.category}/${fixture.id} (${name})`, async () => {
    const probe = findProbe(fixture.id);
    assert.ok(probe, `fixture ${fixture.id} has no matching probe definition; probes are the source of truth`);
    await server.resetWorker();
    const ctx = {
      target: "local",
      baseUrl: server.baseUrl,
      server,
      async send(request, options) {
        const { send } = await import("./lib/harness.mjs");
        return send(server.baseUrl, request, options);
      },
    };
    const result = await probe.run(ctx);
    assert.equal(
      result.ok,
      true,
      [
        `regression ${fixture.id} still reproduces:`,
        `  assertion: ${fixture.assertion}`,
        `  observed now: ${result.detail}`,
        `  recorded then: ${fixture.observed?.detail}`,
      ].join("\n"),
    );
  });
}
