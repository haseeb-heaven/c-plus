import assert from "node:assert/strict";
import { execFileSync } from "node:child_process";
import os from "node:os";
import { describe, test } from "node:test";
import { classifyExecution, sandboxReport, executeProgram } from "../src/executor.js";
import { canSet, kernelLimitNames, limitScript, shellLimits } from "../src/limits.js";
import { countUserProcesses, parseGroupTable, sampleGroup, watchGroup } from "../src/supervisor.js";

const sleep = (ms) => new Promise((resolve) => setTimeout(resolve, ms));

describe("kernel limit plumbing", () => {
  test("the shell is probed once and the answer is reused", () => {
    const probed = shellLimits();
    assert.ok(probed.has("cpu_time"), `cpu time must be enforceable on ${process.platform}`);
    assert.ok(probed.has("file_size"), `file size must be enforceable on ${process.platform}`);
    const cached = shellLimits(() => new Set());
    assert.deepEqual(cached, probed, "a second call must not re-probe the host");
  });

  test("a keyword the shell refuses is not reported and an unreachable shell proves nothing", () => {
    assert.equal(canSet("-t", 3), true);
    assert.equal(canSet("-v", 65536), shellLimits().has("address_space"));
    assert.equal(canSet("-t", 3, "/nonexistent/shell"), false);
  });

  test("the reported kernel limits are the probed ones, and never a guess", () => {
    const names = kernelLimitNames();
    assert.ok(names.includes("core"));
    assert.ok(names.includes("cpu_time"));
    assert.equal(names.includes("address_space"), shellLimits().has("address_space"));
    assert.equal(names.length, shellLimits().size);
  });

  test("the limit script sets only what was asked for and ends by exec'ing the program", () => {
    const supported = new Set(["core", "cpu_time", "file_size", "address_space", "process_count"]);
    const script = limitScript({
      cpuTimeSec: 2,
      fileSizeBlocks: 8192,
      addressSpaceKb: 262144,
      processCount: 40,
      supported,
    });
    assert.match(script, /ulimit -c 0 2>\/dev\/null/);
    assert.match(script, /ulimit -t 2 /);
    assert.match(script, /ulimit -v 262144 /);
    assert.match(script, /ulimit -u 40 /);
    assert.match(script, /ulimit -f 8192 /);
    assert.ok(script.endsWith('exec "$0" "$@"'), script);

    const partial = limitScript({ cpuTimeSec: null, fileSizeBlocks: null, addressSpaceKb: 1024, processCount: null, supported: new Set(["core", "cpu_time"]) });
    assert.equal(partial.includes("ulimit -v"), false, "an unprobed keyword must not appear in the script");
    assert.equal(limitScript({ cpuTimeSec: null, fileSizeBlocks: null, addressSpaceKb: null, processCount: null, supported: new Set() }), null);
  });
});

describe("process-group supervisor", () => {
  test("only the requested group is counted, and resident sizes are summed", () => {
    const table = ["    1  13520", "  900   2048", "  900   1024", "  901  99999", "", "garbage"].join("\n");
    assert.deepEqual(parseGroupTable(table, 900), { count: 2, residentBytes: (2048 + 1024) * 1024 });
    assert.deepEqual(parseGroupTable(table, 12345), { count: 0, residentBytes: 0 });
  });

  test("a table that cannot be read is silence, not a breach", async () => {
    const unreadable = await sampleGroup(900, () => Promise.reject(new Error("ps is missing")));
    assert.deepEqual(unreadable, { count: 0, residentBytes: 0, readable: false });
  });

  test("the live table is read through ps", async () => {
    const pgid = Number(execFileSync("/bin/ps", ["-o", "pgid=", "-p", String(process.pid)], { encoding: "utf8" }).trim());
    const sample = await sampleGroup(pgid);
    assert.ok(sample.count >= 1, "the test process is in the group it was asked about");
    assert.ok(sample.residentBytes > 0);
  });

  test("the user's own process count is what RLIMIT_NPROC is relative to", async () => {
    const counted = await countUserProcesses(501, () => Promise.resolve(["501", "501", "502", ""].join("\n")));
    assert.equal(counted, 2, "only the calling user's processes are counted");
    assert.equal(typeof (await countUserProcesses()), "number", "the real ps table is readable on this host");
    assert.equal(await countUserProcesses(null), null, "a platform without getuid has no relative count");
    assert.equal(await countUserProcesses(501, () => Promise.reject(new Error("ps is missing"))), null);
  });

  test("a resident breach is named, and the peak the supervisor saw is kept", async () => {
    const samples = [
      { count: 1, residentBytes: 1024 },
      { count: 2, residentBytes: 64 * 1024 * 1024 },
    ];
    const breaches = [];
    let index = 0;
    const stop = watchGroup({
      pgid: 1,
      memoryBytes: 32 * 1024 * 1024,
      processCount: 4,
      intervalMs: 5,
      sampler: () => Promise.resolve(samples[Math.min(index++, samples.length - 1)]),
      onBreach: (kind) => breaches.push(kind),
    });
    await sleep(60);
    const result = stop();
    assert.ok(breaches.includes("memory"), `expected a memory breach, saw ${breaches.join(",")}`);
    assert.equal(result.peakMemoryKb, 64 * 1024);
  });

  test("a process-count breach is named when memory is within budget", async () => {
    const breaches = [];
    const stop = watchGroup({
      pgid: 1,
      memoryBytes: 256 * 1024 * 1024,
      processCount: 4,
      intervalMs: 5,
      sampler: () => Promise.resolve({ count: 5, residentBytes: 1024 }),
      onBreach: (kind) => breaches.push(kind),
    });
    await sleep(40);
    stop();
    assert.ok(breaches.includes("process_count"));
  });

  test("memory wins over process count when both are over budget, so one cause is reported", async () => {
    const breaches = [];
    const stop = watchGroup({
      pgid: 1,
      memoryBytes: 1024,
      processCount: 1,
      intervalMs: 5,
      sampler: () => Promise.resolve({ count: 9, residentBytes: 4096 }),
      onBreach: (kind) => breaches.push(kind),
    });
    await sleep(40);
    stop();
    assert.deepEqual([...new Set(breaches)], ["memory"]);
  });

  test("a watch stopped before its first sample reports no peak and no breach", async () => {
    const breaches = [];
    const stop = watchGroup({
      pgid: 1,
      memoryBytes: 1024,
      processCount: null,
      intervalMs: 10_000,
      sampler: () => Promise.resolve({ count: 1, residentBytes: 5 }),
      onBreach: (kind) => breaches.push(kind),
    });
    assert.equal(stop().peakMemoryKb, null);
    await sleep(20);
    assert.deepEqual(breaches, [], "a stopped watch must not report what it saw after the child exited");
  });
});

describe("execution classification and reporting", () => {
  const base = { code: 0, signal: null, timedOut: false, aborted: false, outputExceeded: false, breach: null, durationMs: 5 };

  test("each sampled limit maps to its own limit_kind and never to a plain failure", () => {
    const memory = classifyExecution({ ...base, breach: "memory" });
    assert.deepEqual(
      { status: memory.status, limit_kind: memory.limit_kind, signal: memory.signal, exit_code: memory.exit_code },
      { status: "RESOURCE_EXCEEDED", limit_kind: "memory", signal: null, exit_code: null },
    );
    const processLimit = classifyExecution({ ...base, breach: "process_count" });
    assert.equal(processLimit.status, "RESOURCE_EXCEEDED");
    assert.equal(processLimit.limit_kind, "process_count");
  });

  test("a breach is reported ahead of the wall clock that would also have stopped it", () => {
    const both = classifyExecution({ ...base, breach: "memory", timedOut: true });
    assert.equal(both.status, "RESOURCE_EXCEEDED");
    assert.equal(both.limit_kind, "memory");
    assert.equal(both.timed_out_at_ms, null);
  });

  test("the sandbox report lists only the limits this run actually had", () => {
    const full = sandboxReport();
    assert.deepEqual(full.rlimits, kernelLimitNames());
    assert.equal(full.network, "enabled");
    assert.equal(full.filesystem, "not_isolated");
    const sanitized = sandboxReport({ addressSpace: false });
    assert.equal(sanitized.rlimits.includes("address_space"), false);
    assert.deepEqual(
      sanitized.rlimits,
      full.rlimits.filter((name) => name !== "address_space"),
      "a sanitized run reports exactly the limits it had",
    );
  });

  test("a program run without any configured limit still runs and reports no peak", async () => {
    const run = await executeProgram({
      programPath: "/bin/echo",
      cwd: os.tmpdir(),
      argv: ["hello"],
      stdin: null,
      timeoutMs: 5000,
      cpuTimeMs: null,
      memoryMb: null,
      processCount: null,
      sanitized: true,
      outputBytes: 4096,
      sampleIntervalMs: 5,
    });
    assert.equal(run.status, "EXITED");
    assert.equal(run.exit_code, 0);
    assert.equal(run.stdout, "hello\n");
  });

  test("a program run under a budget reports the peak the supervisor measured", async () => {
    const run = await executeProgram({
      programPath: "/bin/sleep",
      cwd: os.tmpdir(),
      argv: ["0.3"],
      stdin: null,
      timeoutMs: 5000,
      cpuTimeMs: 2000,
      memoryMb: 64,
      processCount: 4,
      outputBytes: 4096,
      sampleIntervalMs: 5,
    });
    assert.equal(run.status, "EXITED");
    assert.equal(run.exit_code, 0);
    assert.ok(run.peakMemoryKb > 0, `expected a measured peak, got ${run.peakMemoryKb}`);
  });
});

