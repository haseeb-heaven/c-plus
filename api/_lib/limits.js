import { createHash } from "node:crypto";

/**
 * The hosted functions are stateless and shared across callers, so the only
 * cheap abuse control that needs no external store is a per-instance counter:
 * each warm function instance keeps fixed-window allowances per caller and
 * forgets them on cold start. That bounds a single instance's spend, not a
 * deployment-wide quota, and the docs say so.
 */
const DEFAULTS = {
  rateRequests: 10,
  rateWindowMs: 60_000,
  dailyQuota: 100,
  compileRequests: 10,
  runRequests: 4,
  maxConcurrentJobs: 4,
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
    compileRequests: envInt("CPLUS_API_RATE_LIMIT_COMPILE_REQUESTS", DEFAULTS.compileRequests, 1),
    runRequests: envInt("CPLUS_API_RATE_LIMIT_RUN_REQUESTS", DEFAULTS.runRequests, 1),
    maxConcurrentJobs: envInt("CPLUS_API_MAX_CONCURRENT_JOBS", DEFAULTS.maxConcurrentJobs, 1),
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
let activeJobs = 0;

export function resetLimitState() {
  buckets.clear();
  activeJobs = 0;
}

function dayKey(nowMs) {
  return new Date(nowMs).toISOString().slice(0, 10);
}

function secondsUntilUtcMidnight(day, nowMs) {
  const nextDay = Date.parse(`${day}T00:00:00.000Z`) + 86_400_000;
  return Math.max(1, Math.ceil((nextDay - nowMs) / 1000));
}

function secondsUntil(start, windowMs, nowMs) {
  return Math.max(1, Math.ceil((start + windowMs - nowMs) / 1000));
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

/** A scope window starts at its own first request and ends one window later. */
function scopeWindow(bucket, name, nowMs, windowMs) {
  if (nowMs - bucket[name].start >= windowMs) {
    bucket[name] = { start: nowMs, count: 0 };
  }
  return bucket[name];
}

/**
 * One admitted request per call. `rate` denies past the per-window allowance,
 * `quota` past the per-UTC-day allowance, and `compile`/`run` past the
 * per-scope allowance; each returns the seconds until the counter that refused
 * resets so the response can carry `Retry-After`.
 *
 * The scope is `compile` for `/api/check` and `/api/compile`, and `run` for
 * `/api/run`, which compiles as well as executes and is charged to both.
 */
export function admit(identity, options = {}) {
  const nowMs = options.nowMs ?? Date.now();
  const scope = options.scope ?? "compile";
  const config = limitConfig();
  const day = dayKey(nowMs);
  const windowMs = config.rateWindowMs;
  let bucket = buckets.get(identity);
  if (!bucket) {
    bucket = {
      windowStart: nowMs,
      windowCount: 0,
      day,
      dayCount: 0,
      compile: { start: nowMs, count: 0 },
      run: { start: nowMs, count: 0 },
    };
    buckets.set(identity, bucket);
  }
  if (nowMs - bucket.windowStart >= windowMs) {
    bucket.windowStart = nowMs;
    bucket.windowCount = 0;
  }
  if (bucket.day !== day) {
    bucket.day = day;
    bucket.dayCount = 0;
  }
  const windowSeconds = Math.max(1, Math.round(windowMs / 1000));

  if (bucket.windowCount >= config.rateRequests) {
    const retryAfterSeconds = secondsUntil(bucket.windowStart, windowMs, nowMs);
    return {
      allowed: false,
      reason: "rate",
      limit: config.rateRequests,
      remaining: 0,
      windowSeconds,
      retryAfterSeconds,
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
  const compile = scopeWindow(bucket, "compile", nowMs, windowMs);
  if (compile.count >= config.compileRequests) {
    return {
      allowed: false,
      reason: "compile",
      limit: config.compileRequests,
      remaining: 0,
      windowSeconds,
      retryAfterSeconds: secondsUntil(compile.start, windowMs, nowMs),
    };
  }
  let run = null;
  if (scope === "run") {
    run = scopeWindow(bucket, "run", nowMs, windowMs);
    if (run.count >= config.runRequests) {
      return {
        allowed: false,
        reason: "run",
        limit: config.runRequests,
        remaining: 0,
        windowSeconds,
        retryAfterSeconds: secondsUntil(run.start, windowMs, nowMs),
      };
    }
  }

  bucket.windowCount += 1;
  bucket.dayCount += 1;
  compile.count += 1;
  if (run) run.count += 1;
  if (buckets.size > MAX_BUCKETS) prune(nowMs, config);
  return {
    allowed: true,
    reason: null,
    limit: config.rateRequests,
    remaining: config.rateRequests - bucket.windowCount,
    windowSeconds,
    resetSeconds: secondsUntil(bucket.windowStart, windowMs, nowMs),
    dailyQuota: config.dailyQuota,
    quotaRemaining: config.dailyQuota - bucket.dayCount,
    quotaResetSeconds: secondsUntilUtcMidnight(day, nowMs),
  };
}

/**
 * One compile or execution job in this instance. The count is per warm
 * function instance; it does not cap the deployment, whose instances hold
 * separate counters and never see each other's jobs.
 */
export function acquireJob() {
  const config = limitConfig();
  if (activeJobs >= config.maxConcurrentJobs) {
    return {
      allowed: false,
      limit: config.maxConcurrentJobs,
      active: activeJobs,
      retryAfterSeconds: 1,
    };
  }
  activeJobs += 1;
  return { allowed: true, limit: config.maxConcurrentJobs, active: activeJobs, retryAfterSeconds: 1 };
}

export function releaseJob() {
  if (activeJobs > 0) activeJobs -= 1;
}
