import http from "node:http";
import { ApiError, problems } from "./problem.js";
import { LIMITS } from "./config.js";
import { createService, newRequestId } from "./service.js";

const MAX_BODY_BYTES = LIMITS.source_bytes + 256 * 1024;
const CLIENT_ID = /^[A-Za-z0-9._-]{8,64}$/;

export function writeSafely(res, status, payload, headers) {
  if (res.writableEnded || res.destroyed) return;
  try {
    res.writeHead(status, headers);
    res.end(payload);
  } catch {
    res.destroy();
  }
}

function sendJson(res, status, body, headers = {}) {
  const payload = Buffer.from(JSON.stringify(body), "utf8");
  writeSafely(res, status, payload, {
    "content-type": "application/json; charset=utf-8",
    "content-length": payload.length,
    "cache-control": "no-store",
    ...headers,
  });
}

function sendProblem(res, error, requestId) {
  const payload = Buffer.from(JSON.stringify(error.toJSON(requestId)), "utf8");
  const headers = {
    "content-type": "application/problem+json; charset=utf-8",
    "content-length": payload.length,
    "cache-control": "no-store",
    "x-request-id": requestId,
  };
  if (error.retryAfterSeconds) headers["retry-after"] = String(error.retryAfterSeconds);
  writeSafely(res, error.status, payload, headers);
}

function readBody(req) {
  return new Promise((resolve, reject) => {
    const chunks = [];
    let size = 0;
    let overflow = false;
    let settled = false;
    let drainTimer = null;
    const fail = () => {
      if (settled) return;
      settled = true;
      if (drainTimer) clearTimeout(drainTimer);
      chunks.length = 0;
      reject(problems.tooLarge(`request body exceeds ${MAX_BODY_BYTES} bytes`));
    };
    req.on("data", (chunk) => {
      if (settled) return;
      size += chunk.length;
      if (size > MAX_BODY_BYTES) {
        overflow = true;
        if (!drainTimer) {
          drainTimer = setTimeout(fail, 250);
          drainTimer.unref?.();
        }
        return;
      }
      chunks.push(chunk);
    });
    req.on("end", () => {
      if (overflow) fail();
      else if (!settled) {
        settled = true;
        resolve(Buffer.concat(chunks).toString("utf8"));
      }
    });
    req.on("error", (error) => {
      if (settled) return;
      settled = true;
      if (drainTimer) clearTimeout(drainTimer);
      reject(error);
    });
  });
}

function authorized(config, req) {
  if (config.authMode === "dev") return true;
  const header = req.headers.authorization ?? "";
  const match = /^Bearer\s+(.+)$/i.exec(header);
  return Boolean(match && config.keys.has(match[1].trim()));
}

export function createServer(config, service = createService(config)) {
  const server = http.createServer(async (req, res) => {
    const supplied = req.headers["x-request-id"];
    let requestId = newRequestId();
    let url;
    try {
      url = new URL(req.url ?? "/", "http://localhost");
    } catch {
      sendProblem(
        res,
        new ApiError({
          status: 400,
          slug: "invalid-request-target",
          title: "Malformed request target",
          detail: "The request target could not be parsed as a URL path.",
        }),
        requestId,
      );
      return;
    }

    if (supplied !== undefined) {
      if (typeof supplied !== "string" || !CLIENT_ID.test(supplied)) {
        sendProblem(
          res,
          new ApiError({
            status: 400,
            slug: "invalid-request-id",
            title: "Malformed X-Request-Id",
            detail: "X-Request-Id must be 8-64 characters of [A-Za-z0-9._-].",
          }),
          requestId,
        );
        return;
      }
      requestId = supplied;
    }

    res.on("error", () => {});
    const controller = new AbortController();
    // `req` closes as soon as its body is consumed, which is not a disconnect
    // and would abort every in-flight compile. The response closing without
    // being finished is the actual signal that the caller went away.
    res.on("close", () => {
      if (!res.writableFinished) controller.abort();
    });

    try {
      const route = `${req.method} ${url.pathname}`;

      if (route === "GET /v1/version") {
        sendJson(res, 200, await service.version(), { "x-request-id": requestId });
        return;
      }
      if (route === "GET /v1/health") {
        sendJson(res, 200, await service.health(), { "x-request-id": requestId });
        return;
      }

      const artifactMatch = /^\/v1\/artifacts\/([0-9a-f]{32})$/.exec(url.pathname);
      if (artifactMatch && req.method === "GET") {
        if (!authorized(config, req)) throw problems.unauthenticated();
        const found = service.artifact(artifactMatch[1]);
        const entry = found.entry;
        res.writeHead(200, {
          "content-type": entry.media_type,
          "content-length": found.bytes.length,
          "content-disposition": `attachment; filename="${entry.kind}-${entry.artifact_id.slice(0, 8)}"`,
          "cache-control": "private, no-store",
          "x-artifact-sha256": entry.sha256,
          "x-request-id": requestId,
        });
        res.end(found.bytes);
        return;
      }

      const handlers = {
        "POST /v1/check": () => service.check.bind(service),
        "POST /v1/compile": () => service.compile.bind(service),
        "POST /v1/run": () => service.run.bind(service),
      };

      if (handlers[route]) {
        if (!authorized(config, req)) throw problems.unauthenticated();
        const contentType = String(req.headers["content-type"] ?? "").split(";")[0].trim().toLowerCase();
        if (contentType !== "application/json") throw problems.unsupportedMediaType();
        if (!service.admit()) {
          throw problems.rateLimited("too many concurrent requests for this deployment", 1);
        }
        try {
          const declared = Number.parseInt(String(req.headers["content-length"] ?? ""), 10);
          if (Number.isFinite(declared) && declared > MAX_BODY_BYTES) {
            throw problems.tooLarge(`request body exceeds ${MAX_BODY_BYTES} bytes`);
          }
          const raw = await readBody(req);
          let body;
          try {
            body = JSON.parse(raw);
          } catch {
            throw problems.invalidJson("body must be a JSON object matching the request schema");
          }
          const handler = handlers[route]();
          const result = await handler(body, controller.signal, requestId);
          sendJson(res, 200, result, { "x-request-id": requestId });
          return;
        } finally {
          service.release();
        }
      }

      if (["/v1/check", "/v1/compile", "/v1/run", "/v1/version", "/v1/health"].includes(url.pathname)) {
        throw new ApiError({
          status: 405,
          slug: "method-not-allowed",
          title: "Method not allowed",
          detail: `${req.method} is not supported on ${url.pathname}.`,
        });
      }

      throw new ApiError({
        status: 404,
        slug: "not-found",
        title: "No such endpoint",
        detail: `${url.pathname} is not part of the /v1 contract.`,
      });
    } catch (error) {
      if (error instanceof ApiError) {
        sendProblem(res, error, requestId);
        return;
      }
      if (error && error.cancelled) {
        if (!res.writableEnded) res.destroy();
        return;
      }
      sendProblem(res, problems.internal(error?.message ? String(error.message).slice(0, 300) : "unexpected failure"), requestId);
      return;
    }
  });

  server.on("close", () => service.close());
  return server;
}
