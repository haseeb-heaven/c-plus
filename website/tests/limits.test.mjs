/*
 * In-memory limiter unit tests: per-caller windows, the compile and execution
 * scopes and the per-instance concurrent-job cap. These call `api/_lib/limits.js`
 * directly, so they run in milliseconds and need no compiler.
 *
 *   node --test website/tests/limits.test.mjs
 */
const { test, beforeEach } = await import("node:test");
const assert = (await import("node:assert/strict")).default;
const { admit, acquireJob, releaseJob, limitConfig, resetLimitState } = await import(
  "../../api/_lib/limits.js"
);

const ENV = [
  "CPLUS_API_RATE_LIMIT_REQUESTS",
  "CPLUS_API_RATE_LIMIT_WINDOW_MS",
  "CPLUS_API_DAILY_QUOTA",
  "CPLUS_API_RATE_LIMIT_COMPILE_REQUESTS",
  "CPLUS_API_RATE_LIMIT_RUN_REQUESTS",
  "CPLUS_API_MAX_CONCURRENT_JOBS",
  "CPLUS_API_MAX_ARTIFACT_BYTES",
  "CPLUS_API_INLINE_ARTIFACT_BYTES",
  "CPLUS_API_ARTIFACT_TTL_SECONDS",
  "CPLUS_API_ARTIFACT_STORE_ENTRIES",
  "CPLUS_API_ARTIFACT_STORE_BYTES",
];

for (const name of ENV) delete process.env[name];
beforeEach(() => resetLimitState());

async function withEnv(values, run) {
  const saved = {};
  for (const [name, value] of Object.entries(values)) {
    saved[name] = process.env[name];
    process.env[name] = String(value);
  }
  resetLimitState();
  try {
    await run();
  } finally {
    for (const [name, value] of Object.entries(saved)) {
      if (value === undefined) delete process.env[name];
      else process.env[name] = value;
    }
    resetLimitState();
  }
}

test("limitConfig falls back to defaults on unset, non-numeric and below-minimum values", () => {
  assert.deepEqual(limitConfig(), {
    rateRequests: 10,
    rateWindowMs: 60000,
    dailyQuota: 100,
    compileRequests: 10,
    runRequests: 4,
    maxConcurrentJobs: 4,
    maxArtifactBytes: 8 * 1024 * 1024,
    inlineArtifactBytes: 768 * 1024,
    artifactTtlSeconds: 300,
    artifactStoreEntries: 64,
    artifactStoreBytes: 32 * 1024 * 1024,
  });
  process.env.CPLUS_API_RATE_LIMIT_COMPILE_REQUESTS = "0";
  process.env.CPLUS_API_RATE_LIMIT_RUN_REQUESTS = "many";
  process.env.CPLUS_API_MAX_CONCURRENT_JOBS = "2";
  try {
    const config = limitConfig();
    assert.equal(config.compileRequests, 10);
    assert.equal(config.runRequests, 4);
    assert.equal(config.maxConcurrentJobs, 2);
  } finally {
    delete process.env.CPLUS_API_RATE_LIMIT_COMPILE_REQUESTS;
    delete process.env.CPLUS_API_RATE_LIMIT_RUN_REQUESTS;
    delete process.env.CPLUS_API_MAX_CONCURRENT_JOBS;
  }
});

test("a compile caller is denied at the compile allowance while another caller is unaffected", async () => {
  await withEnv(
    { CPLUS_API_RATE_LIMIT_REQUESTS: 100, CPLUS_API_RATE_LIMIT_COMPILE_REQUESTS: 2 },
    async () => {
      const now = 1_700_000_000_000;
      const one = admit("ip:one", { scope: "compile", nowMs: now });
      const two = admit("ip:one", { scope: "compile", nowMs: now + 1000 });
      const three = admit("ip:one", { scope: "compile", nowMs: now + 2000 });
      assert.equal(one.allowed, true);
      assert.equal(one.remaining, 99);
      assert.equal(two.allowed, true);
      assert.equal(three.allowed, false);
      assert.equal(three.reason, "compile");
      assert.equal(three.limit, 2);
      assert.equal(three.remaining, 0);
      assert.ok(three.retryAfterSeconds >= 58 && three.retryAfterSeconds <= 60);
      const other = admit("ip:two", { scope: "compile", nowMs: now + 2000 });
      assert.equal(other.allowed, true);
    },
  );
});

test("an execution request is charged to both the compile and the execution scope", async () => {
  await withEnv(
    {
      CPLUS_API_RATE_LIMIT_REQUESTS: 100,
      CPLUS_API_RATE_LIMIT_COMPILE_REQUESTS: 2,
      CPLUS_API_RATE_LIMIT_RUN_REQUESTS: 1,
    },
    async () => {
      const now = 1_700_000_000_000;
      assert.equal(admit("ip:one", { scope: "run", nowMs: now }).allowed, true);
      const second = admit("ip:one", { scope: "run", nowMs: now + 1000 });
      assert.equal(second.allowed, false);
      assert.equal(second.reason, "run");
      assert.equal(second.limit, 1);
      const compile = admit("ip:one", { scope: "compile", nowMs: now + 1000 });
      assert.equal(compile.allowed, true);
      const nextCompile = admit("ip:one", { scope: "compile", nowMs: now + 2000 });
      assert.equal(nextCompile.allowed, false);
      assert.equal(nextCompile.reason, "compile");
      assert.equal(nextCompile.limit, 2);
    },
  );
});

test("a compile-only caller does not consume the execution scope", async () => {
  await withEnv(
    {
      CPLUS_API_RATE_LIMIT_REQUESTS: 100,
      CPLUS_API_RATE_LIMIT_COMPILE_REQUESTS: 100,
      CPLUS_API_RATE_LIMIT_RUN_REQUESTS: 1,
    },
    async () => {
      const now = 1_700_000_000_000;
      for (let i = 0; i < 5; i += 1) {
        assert.equal(admit("ip:one", { scope: "compile", nowMs: now + i }).allowed, true);
      }
      assert.equal(admit("ip:one", { scope: "run", nowMs: now + 10 }).allowed, true);
      const second = admit("ip:one", { scope: "run", nowMs: now + 20 });
      assert.equal(second.allowed, false);
      assert.equal(second.reason, "run");
    },
  );
});

test("the overall window and the daily quota deny before either scope", async () => {
  await withEnv(
    {
      CPLUS_API_RATE_LIMIT_REQUESTS: 1,
      CPLUS_API_RATE_LIMIT_COMPILE_REQUESTS: 1,
      CPLUS_API_RATE_LIMIT_RUN_REQUESTS: 1,
    },
    async () => {
      const now = 1_700_000_000_000;
      assert.equal(admit("ip:one", { scope: "compile", nowMs: now }).allowed, true);
      const second = admit("ip:one", { scope: "compile", nowMs: now + 1 });
      assert.equal(second.allowed, false);
      assert.equal(second.reason, "rate");
      assert.equal(second.limit, 1);
    },
  );
  resetLimitState();
  await withEnv(
    {
      CPLUS_API_RATE_LIMIT_REQUESTS: 100,
      CPLUS_API_RATE_LIMIT_COMPILE_REQUESTS: 100,
      CPLUS_API_DAILY_QUOTA: 1,
    },
    async () => {
      const now = 1_700_000_000_000;
      assert.equal(admit("ip:one", { scope: "compile", nowMs: now }).allowed, true);
      const second = admit("ip:one", { scope: "run", nowMs: now + 1 });
      assert.equal(second.allowed, false);
      assert.equal(second.reason, "quota");
      assert.equal(second.limit, 1);
    },
  );
});

test("the compile scope window restarts one window after its first request", async () => {
  await withEnv(
    {
      CPLUS_API_RATE_LIMIT_REQUESTS: 100,
      CPLUS_API_RATE_LIMIT_WINDOW_MS: 1000,
      CPLUS_API_RATE_LIMIT_COMPILE_REQUESTS: 1,
    },
    async () => {
      const now = 1_700_000_000_000;
      assert.equal(admit("ip:one", { scope: "compile", nowMs: now }).allowed, true);
      const denied = admit("ip:one", { scope: "compile", nowMs: now + 500 });
      assert.equal(denied.allowed, false);
      assert.equal(denied.reason, "compile");
      assert.equal(denied.retryAfterSeconds, 1);
      assert.equal(admit("ip:one", { scope: "compile", nowMs: now + 1000 }).allowed, true);
    },
  );
});

test("the execution scope window restarts on its own schedule", async () => {
  await withEnv(
    {
      CPLUS_API_RATE_LIMIT_REQUESTS: 100,
      CPLUS_API_RATE_LIMIT_WINDOW_MS: 1000,
      CPLUS_API_RATE_LIMIT_COMPILE_REQUESTS: 10,
      CPLUS_API_RATE_LIMIT_RUN_REQUESTS: 1,
    },
    async () => {
      const now = 1_700_000_000_000;
      assert.equal(admit("ip:one", { scope: "run", nowMs: now }).allowed, true);
      const denied = admit("ip:one", { scope: "run", nowMs: now + 500 });
      assert.equal(denied.allowed, false);
      assert.equal(denied.reason, "run");
      assert.equal(denied.retryAfterSeconds, 1);
      assert.equal(admit("ip:one", { scope: "run", nowMs: now + 1000 }).allowed, true);
      const again = admit("ip:one", { scope: "run", nowMs: now + 1200 });
      assert.equal(again.allowed, false);
      assert.equal(again.reason, "run");
      assert.equal(admit("ip:one", { scope: "run", nowMs: now + 2000 }).allowed, true);
    },
  );
});

test("acquireJob caps concurrent jobs per instance and releaseJob frees a slot", async () => {
  await withEnv({ CPLUS_API_MAX_CONCURRENT_JOBS: 2 }, async () => {
    const first = acquireJob();
    const second = acquireJob();
    const third = acquireJob();
    assert.equal(first.allowed, true);
    assert.equal(first.active, 1);
    assert.equal(second.allowed, true);
    assert.equal(third.allowed, false);
    assert.equal(third.limit, 2);
    assert.equal(third.active, 2);
    assert.equal(third.retryAfterSeconds, 1);
    releaseJob();
    const fourth = acquireJob();
    assert.equal(fourth.allowed, true);
    assert.equal(fourth.active, 2);
    releaseJob();
    releaseJob();
    releaseJob();
    assert.equal(acquireJob().allowed, true);
  });
});

test("resetLimitState clears both the buckets and the active jobs", async () => {
  await withEnv({ CPLUS_API_MAX_CONCURRENT_JOBS: 1, CPLUS_API_RATE_LIMIT_REQUESTS: 1 }, async () => {
    assert.equal(admit("ip:one").allowed, true);
    assert.equal(acquireJob().allowed, true);
    assert.equal(admit("ip:one").allowed, false);
    assert.equal(acquireJob().allowed, false);
    resetLimitState();
    assert.equal(admit("ip:one").allowed, true);
    assert.equal(acquireJob().allowed, true);
  });
});
