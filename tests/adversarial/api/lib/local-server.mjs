/*
 * Local staging: the same `api/_lib/handler.js` that Vercel runs, behind a
 * plain node:http server, with the compile/run budgets tightened so an attack
 * that is supposed to be cut off cannot hold the shared laptop for 25 s.
 * Every resource attack targets this instance, never the production URL.
 */
import http from "node:http";

export const LOCAL_BUDGETS = {
  CPLUS_API_COMPILE_BUDGET_MS: "15000",
  CPLUS_API_RUN_BUDGET_MS: "8000",
};

export async function startLocalServer() {
  for (const [name, value] of Object.entries(LOCAL_BUDGETS)) {
    if (!process.env[`ADVERSARIAL_KEEP_${name}`]) process.env[name] = value;
  }
  delete process.env.CPLUS_API_KEYS;
  delete process.env.CPLUS_API_GIT_SHA;
  delete process.env.CPLUS_API_RATE_LIMIT_REQUESTS;
  delete process.env.CPLUS_API_RATE_LIMIT_WINDOW_MS;
  delete process.env.CPLUS_API_DAILY_QUOTA;

  const { serve } = await import("../../../../api/_lib/node.js");
  const { default: landingHandler } = await import("../../../../api/index.js");
  const limits = await import("../../../../api/_lib/limits.js");
  const executor = await import("../../../../api/_lib/executor.js");

  const routes = new Map(
    ["/api/version", "/api/health", "/api/check", "/api/compile", "/api/run"].map((route) => [route, serve(route)]),
  );
  routes.set("/", landingHandler);

  let inFlight = 0;
  const server = http.createServer(async (req, res) => {
    const { pathname } = new URL(req.url, "http://localhost");
    // Unknown /api paths go through the handler so its 404 problem contract is
    // exercised too, not the harness's own route table.
    const handler = routes.get(pathname) ?? (pathname.startsWith("/api") ? serve(pathname) : null);
    if (!handler) {
      res.statusCode = 404;
      res.end("no such route");
      return;
    }
    const chunks = [];
    inFlight += 1;
    try {
      for await (const chunk of req) chunks.push(chunk);
      req.body = Buffer.concat(chunks).toString("utf8");
      await handler(req, res);
    } catch (error) {
      if (!res.headersSent) res.statusCode = 500;
      res.end(String(error?.message ?? error));
    } finally {
      inFlight -= 1;
    }
  });

  await new Promise((resolve) => server.listen(0, "127.0.0.1", resolve));
  const baseUrl = `http://127.0.0.1:${server.address().port}`;

  return {
    baseUrl,
    limits,
    async close() {
      await executor.shutdown().catch(() => {});
      await new Promise((resolve) => server.close(resolve));
    },
    withLimitEnv: async (values, run) => {
      const saved = {};
      for (const [name, value] of Object.entries(values)) {
        saved[name] = process.env[name];
        process.env[name] = String(value);
      }
      limits.resetLimitState();
      try {
        return await run();
      } finally {
        for (const [name, value] of Object.entries(saved)) {
          if (value === undefined) delete process.env[name];
          else process.env[name] = value;
        }
        limits.resetLimitState();
      }
    },
    resetLimits: () => limits.resetLimitState(),
    resetWorker: () => executor.shutdown().catch(() => {}),
  };
}
