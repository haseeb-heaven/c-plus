import { createHash, randomBytes } from "node:crypto";
import { existsSync, mkdirSync, readFileSync, rmSync, statSync, writeFileSync } from "node:fs";
import path from "node:path";

const MEDIA_TYPES = {
  executable: "application/octet-stream",
  object: "application/octet-stream",
  assembly: "text/plain",
  lowered_c: "text/x-c",
};

export class ArtifactStore {
  constructor({ dir, ttlMs }) {
    this.dir = dir;
    this.ttlMs = ttlMs;
    this.entries = new Map();
    mkdirSync(this.dir, { recursive: true, mode: 0o700 });
  }

  /**
   * Artifact ids are 128-bit random capabilities, never derived from a path or
   * a caller-supplied name, and files are written with owner-only permissions.
   * The id is the only way to reach the bytes.
   */
  put({ bytes, kind, target, inlineLimit = 16 * 1024 }) {
    const id = randomBytes(16).toString("hex");
    const filePath = path.join(this.dir, id);
    writeFileSync(filePath, bytes, { mode: 0o600, flag: "wx" });
    const now = Date.now();
    const entry = {
      artifact_id: id,
      kind,
      media_type: MEDIA_TYPES[kind] ?? "application/octet-stream",
      size_bytes: bytes.length,
      sha256: createHash("sha256").update(bytes).digest("hex"),
      target,
      created_at: new Date(now).toISOString(),
      expires_at: new Date(now + this.ttlMs).toISOString(),
      path: filePath,
      textual: kind === "lowered_c" || kind === "assembly",
      inlineLimit,
    };
    this.entries.set(id, entry);
    return entry;
  }

  get(id) {
    const entry = this.entries.get(id);
    if (!entry) return { status: "missing" };
    if (Date.parse(entry.expires_at) <= Date.now()) {
      this.discard(id);
      return { status: "expired" };
    }
    return { status: "ok", entry, bytes: readFileSync(entry.path) };
  }

  descriptor(entry, inlineText = null, truncated = false) {
    return {
      artifact_id: entry.artifact_id,
      kind: entry.kind,
      media_type: entry.media_type,
      size_bytes: entry.size_bytes,
      sha256: entry.sha256,
      target: entry.target,
      created_at: entry.created_at,
      expires_at: entry.expires_at,
      inline_text: inlineText,
      truncated,
    };
  }

  discard(id) {
    const entry = this.entries.get(id);
    if (!entry) return;
    this.entries.delete(id);
    try {
      rmSync(entry.path, { force: true });
    } catch {
      /* swept later */
    }
  }

  sweep() {
    let reclaimed = 0;
    for (const [id, entry] of this.entries) {
      if (Date.parse(entry.expires_at) <= Date.now()) {
        this.discard(id);
        reclaimed += 1;
      }
    }
    return reclaimed;
  }

  close() {
    for (const id of [...this.entries.keys()]) this.discard(id);
    try {
      rmSync(this.dir, { recursive: true, force: true });
    } catch {
      /* best effort */
    }
  }

  writable() {
    try {
      return existsSync(this.dir) && statSync(this.dir).isDirectory();
    } catch {
      return false;
    }
  }
}
