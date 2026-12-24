#!/usr/bin/env node
/*
 * Adversarial test runner for the hosted C+ compiler API.
 *
 *   node tests/adversarial/api/run.mjs --target local          # local staging + resource attacks
 *   node tests/adversarial/api/run.mjs --target production     # non-destructive live checks only
 *
 * `--target production` never sends resource attacks, concurrency bursts, or
 * anything above `--max-quota-posts` (default 12, hard cap 20) admitted POSTs.
 * `--target local` boots the same serverless handler behind a local http server
 * and runs the full P0/P1/P2 suite, including the WASI timeout, memory,
 * filesystem and network probes.
 */
import path from "node:path";
import { fileURLToPath } from "node:url";
import { runSuite } from "./lib/harness.mjs";
import { startLocalServer } from "./lib/local-server.mjs";
import { allProbes, CATEGORIES } from "./probes/index.mjs";

const PRODUCTION_URL = "https://cplus-api.vercel.app";
const HERE = path.dirname(fileURLToPath(import.meta.url));
const DEFAULT_OUT = path.resolve(HERE, "..", "reports");
const HARD_QUOTA_CAP = 20;

function parseArgs(argv) {
  const options = {
    target: "local",
    maxQuotaPosts: null,
    out: DEFAULT_OUT,
    categories: null,
    list: false,
    help: false,
  };
  for (let i = 0; i < argv.length; i++) {
    const arg = argv[i];
    if (arg === "--target") options.target = argv[++i];
    else if (arg === "--max-quota-posts") options.maxQuotaPosts = Number(argv[++i]);
    else if (arg === "--out") options.out = path.resolve(argv[++i]);
    else if (arg === "--category") options.categories = argv[++i].split(",").map((s) => s.trim()).filter(Boolean);
    else if (arg === "--list") options.list = true;
    else if (arg === "--help" || arg === "-h") options.help = true;
    else throw new Error(`unknown argument: ${arg}`);
  }
  return options;
}

function usage() {
  console.log(
    [
      "Usage: node tests/adversarial/api/run.mjs --target <local|production> [options]",
      "",
      "Options:",
      "  --target local|production   Where the suite runs (default: local)",
      "  --max-quota-posts N         Cap on admitted POSTs for production (default 12, hard cap 20)",
      "  --category a,b              Restrict to these categories",
      "  --out DIR                   Report directory (default tests/adversarial/reports)",
      "  --list                      List probes and exit",
      "",
      `Categories: ${CATEGORIES.join(", ")}`,
    ].join("\n"),
  );
}

async function main() {
  const options = parseArgs(process.argv.slice(2));
  if (options.help) {
    usage();
    return;
  }
  if (!["local", "production"].includes(options.target)) {
    throw new Error(`--target must be local or production, got ${options.target}`);
  }
  let probes = allProbes();
  if (options.categories) {
    for (const category of options.categories) {
      if (!CATEGORIES.includes(category)) throw new Error(`unknown category: ${category}`);
    }
    probes = probes.filter((probe) => options.categories.includes(probe.category));
  }
  if (options.list) {
    for (const probe of probes) {
      const targets = probe.targets === "both" ? "local+production" : Array.isArray(probe.targets) ? probe.targets.join(",") : probe.targets;
      console.log(`${probe.priority} ${probe.category}/${probe.id} [${targets}] quota=${probe.cost ?? "none"}`);
    }
    return;
  }

  let server = null;
  let baseUrl;
  if (options.target === "local") {
    server = await startLocalServer();
    baseUrl = server.baseUrl;
    console.log(`[adversarial] local staging at ${baseUrl} (compile budget ${process.env.CPLUS_API_COMPILE_BUDGET_MS} ms, run budget ${process.env.CPLUS_API_RUN_BUDGET_MS} ms)`);
  } else {
    const maxQuota = options.maxQuotaPosts ?? 12;
    if (!Number.isFinite(maxQuota) || maxQuota < 1 || maxQuota > HARD_QUOTA_CAP) {
      throw new Error(`--max-quota-posts must be 1..${HARD_QUOTA_CAP} for production`);
    }
    options.maxQuotaPosts = maxQuota;
    baseUrl = PRODUCTION_URL;
    console.log(`[adversarial] production ${baseUrl} — non-destructive checks, admitted POST budget ${maxQuota}`);
  }

  try {
    const { report, reportPath, regressions } = await runSuite({
      target: options.target,
      baseUrl,
      probes,
      maxQuotaPosts: options.maxQuotaPosts ?? 0,
      outputDir: options.out,
      server,
      regressionDir: path.resolve(HERE, "regressions"),
    });
    console.log(`\n[adversarial] target=${report.target} probes=${report.counts.total} passed=${report.counts.passed} failed=${report.counts.failed} skipped=${report.counts.skipped} duration=${report.duration_ms} ms`);
    if (report.target === "production") {
      console.log(`[adversarial] admitted POSTs used: ${report.budget.quota_posts_used}/${report.budget.max_quota_posts}`);
    }
    for (const [category, counts] of Object.entries(report.counts.by_category)) {
      console.log(`  ${category.padEnd(24)} total=${counts.total} pass=${counts.passed} fail=${counts.failed} skip=${counts.skipped}`);
    }
    if (report.findings.length > 0) {
      console.log("\n[adversarial] findings:");
      for (const finding of report.findings) {
        console.log(`  [${finding.severity}] ${finding.id} (${finding.verdict}): ${finding.detail}`);
      }
    }
    console.log(`\n[adversarial] report: ${reportPath}`);
    console.log(`[adversarial] latest target report: ${path.join(options.out, `latest-${report.target}.json`)}`);
    if (regressions.length > 0) {
      console.log(`[adversarial] regression fixtures written: ${regressions.join(", ")}`);
    }
    process.exitCode = report.counts.failed > 0 ? 1 : 0;
  } finally {
    if (server) await server.close();
  }
}

main().catch((error) => {
  console.error(`[adversarial] failed: ${error?.stack ?? error}`);
  process.exitCode = 2;
});
