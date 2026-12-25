import { createHash } from "node:crypto";

/**
 * The hosted functions are stateless and shared across callers, so the only
 * cheap abuse control that needs no external store is a per-instance counter:
 * each warm function instance keeps a fixed-window allowance per caller and
 * forgets it on cold start. That bounds a single instance's spend, not a
 * deployment-wide quota, and the docs say so.
 */
const DEFAULTS = {
  rateRequests: 10,
  rateWindowMs: 60_000,
  dailyQuota: 100,
  maxArtifactBytes: 8 * 1024 * 1024,
  inlineArtifactBytes: 768 * 1024,
  artifactTtlSeconds: 300,
  artifactStoreEntries: 64,
  artifactStoreBytes: 32 * 1024 * 1024,
};

/** Nothing from a request is persisted: only hashed caller ids, counts and short-lived artifact bytes stay in memory. */
export const RETENTION = {
  source: "request_only",
  artifacts: "in_memory_ttl_only",
  request_logs: "no_source_or_output",
  counters: "in_memory_window_only",
};

function envInt(name, fallback, min) {
  const value = Number.parseInt(process.env[name] ?? "", 10);
  return Number.isFinite(value) && value >= min ? value : fallback;
}

export function limitConfig() {
  return {
    rateRequests: envInt("CPLUS_API_RATE_LIMIT_REQUESTS", DEFAULTS.rateRequests, 1),
    rateWindowMs: envInt("CPLUS_API_RATE_LIMIT_WINDOW_MS", DEFAULTS.rateWindowMs, 1000),
    dailyQuota: envInt("CPLUS_API_DAILY_QUOTA", DEFAULTS.dailyQuota, 1),
    maxArtifactBytes: envInt("CPLUS_API_MAX_ARTIFACT_BYTES", DEFAULTS.maxArtifactBytes, 1),
    inlineArtifactBytes: envInt("CPLUS_API_INLINE_ARTIFACT_BYTES", DEFAULTS.inlineArtifactBytes, 1),
    artifactTtlSeconds: envInt("CPLUS_API_ARTIFACT_TTL_SECONDS", DEFAULTS.artifactTtlSeconds, 1),
    artifactStoreEntries: envInt("CPLUS_API_ARTIFACT_STORE_ENTRIES", DEFAULTS.artifactStoreEntries, 1),
    artifactStoreBytes: envInt("CPLUS_API_ARTIFACT_STORE_BYTES", DEFAULTS.artifactStoreBytes, 1),
  };
}

/** A bearer key or client IP is reduced to a digest before it is held in memory. */
export function hashIdentity(kind, value) {
  const digest = createHash("sha256").update(value).digest("hex").slice(0, 16);
  return `${kind}:${digest}`;
}

const buckets = new Map();
const MAX_BUCKETS = 4096;

export function resetLimitState() {
  buckets.clear();
}

function dayKey(nowMs) {
  return new Date(nowMs).toISOString().slice(0, 10);
}

function secondsUntilUtcMidnight(day, nowMs) {
  const nextDay = Date.parse(`${day}T00:00:00.000Z`) + 86_400_000;
  return Math.max(1, Math.ceil((nextDay - nowMs) / 1000));
}

function prune(nowMs, config) {
  const day = dayKey(nowMs);
  for (const [identity, bucket] of buckets) {
    if (bucket.day !== day && nowMs - bucket.windowStart >= config.rateWindowMs) buckets.delete(identity);
  }
  for (const identity of buckets.keys()) {
    if (buckets.size <= MAX_BUCKETS) break;
    buckets.delete(identity);
  }
}

/**
 * One admitted request per call. `rate` denies past the per-window allowance,
 * `quota` past the per-UTC-day allowance; both return the seconds until the
 * counter resets so the response can carry `Retry-After`.
 */
export function admit(identity, nowMs = Date.now()) {
  const config = limitConfig();
  const day = dayKey(nowMs);
  let bucket = buckets.get(identity);
  if (!bucket) {
    bucket = { windowStart: nowMs, windowCount: 0, day, dayCount: 0 };
    buckets.set(identity, bucket);
  }
  if (nowMs - bucket.windowStart >= config.rateWindowMs) {
    bucket.windowStart = nowMs;
    bucket.windowCount = 0;
  }
  if (bucket.day !== day) {
    bucket.day = day;
    bucket.dayCount = 0;
  }
  const windowSeconds = Math.max(1, Math.round(config.rateWindowMs / 1000));

  if (bucket.windowCount >= config.rateRequests) {
    return {
      allowed: false,
      reason: "rate",
      limit: config.rateRequests,
      remaining: 0,
      windowSeconds,
      retryAfterSeconds: Math.max(1, Math.ceil((bucket.windowStart + config.rateWindowMs - nowMs) / 1000)),
    };
  }
  if (bucket.dayCount >= config.dailyQuota) {
    return {
      allowed: false,
      reason: "quota",
      limit: config.dailyQuota,
      remaining: 0,
      windowSeconds,
      retryAfterSeconds: secondsUntilUtcMidnight(day, nowMs),
    };
  }

  bucket.windowCount += 1;
  bucket.dayCount += 1;
  if (buckets.size > MAX_BUCKETS) prune(nowMs, config);
  return {
    allowed: true,
    reason: null,
    limit: config.rateRequests,
    remaining: config.rateRequests - bucket.windowCount,
    windowSeconds,
    resetSeconds: Math.max(1, Math.ceil((bucket.windowStart + config.rateWindowMs - nowMs) / 1000)),
    dailyQuota: config.dailyQuota,
    quotaRemaining: config.dailyQuota - bucket.dayCount,
    quotaResetSeconds: secondsUntilUtcMidnight(day, nowMs),
  };
}
