import { createHash, randomBytes } from "node:crypto";
import { limitConfig } from "./limits.js";

/**
 * Serverless functions keep no shared storage, so compiled modules live in a
 * bounded map inside one warm instance only: fixed entry count, fixed total
 * bytes and a fixed TTL. A cold start, another instance or an expired TTL means
 * the artifact is gone and retrieval answers 404; the opt-in inline response is
 * the path that always carries the bytes. Ids are 128-bit random capabilities
 * and each entry is bound to the digest of the caller that compiled it, so a
 * different caller asking for the same id gets the same 404 as an unknown id.
 */
const entries = new Map();
let totalBytes = 0;

export function resetArtifactState() {
  entries.clear();
  totalBytes = 0;
}

function drop(id) {
  const entry = entries.get(id);
  if (!entry) return;
  entries.delete(id);
  totalBytes -= entry.bytes.length;
}

function pruneExpired(nowMs) {
  for (const [id, entry] of entries) {
    if (entry.expiresAtMs <= nowMs) drop(id);
  }
}

export function putArtifact(identity, bytes) {
  const config = limitConfig();
  if (bytes.length > config.maxArtifactBytes || bytes.length > config.artifactStoreBytes) return null;
  const nowMs = Date.now();
  pruneExpired(nowMs);
  while (entries.size >= config.artifactStoreEntries || totalBytes + bytes.length > config.artifactStoreBytes) {
    const oldest = entries.keys().next().value;
    if (oldest === undefined) break;
    drop(oldest);
  }
  if (totalBytes + bytes.length > config.artifactStoreBytes) return null;
  const id = randomBytes(16).toString("hex");
  const copy = Buffer.from(bytes);
  const entry = {
    identity,
    bytes: copy,
    sha256: createHash("sha256").update(copy).digest("hex"),
    expiresAtMs: nowMs + config.artifactTtlSeconds * 1000,
  };
  entries.set(id, entry);
  totalBytes += entry.bytes.length;
  return { id, expiresAt: new Date(entry.expiresAtMs).toISOString() };
}

export function getArtifact(identity, id) {
  if (typeof id !== "string" || !/^[0-9a-f]{32}$/.test(id)) return null;
  const entry = entries.get(id);
  if (!entry) return null;
  if (entry.expiresAtMs <= Date.now()) {
    drop(id);
    return null;
  }
  if (identity === null || entry.identity !== identity) return null;
  return { bytes: entry.bytes, sha256: entry.sha256 };
}
