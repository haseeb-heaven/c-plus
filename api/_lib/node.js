import { handle } from "./handler.js";

/**
 * Vercel's Node (req, res) adapter for one fixed route. The body is re-serialised
 * when the platform already parsed it, so the handler always validates the same
 * text whether the request arrived here or through a plain http server.
 */
export function serve(fixedPathname) {
  return async function handler(req, res) {
    const raw = typeof req.body === "string" ? req.body : req.body === undefined || req.body === null ? "" : JSON.stringify(req.body);
    const pathname = fixedPathname ?? new URL(req.url ?? "/", "http://localhost").pathname;
    const result = await handle({
      method: req.method,
      pathname,
      headers: req.headers ?? {},
      body: raw,
    });
    for (const [name, value] of Object.entries(result.headers)) res.setHeader(name, value);
    res.statusCode = result.status;
    res.end(result.body);
  };
}
