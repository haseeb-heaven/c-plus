import { spawn } from "node:child_process";
import { accessSync, constants } from "node:fs";
import { limitScript } from "./limits.js";
import { watchGroup } from "./supervisor.js";

const MINIMAL_PATH = "/usr/bin:/bin:/usr/sbin:/sbin";

/**
 * The worker environment is built from scratch rather than inherited.
 * compiler/Driver/Driver.cpp resolves CPLUS_ROOT, CPLUS_INCLUDE, CPLUS_CLANG,
 * CPLUS_RUNTIME_LIB and CPLUS_CONTRACT_PATH from the environment in
 * non-strict modes, so an inherited environment would be a toolchain
 * substitution surface. Nothing here comes from a request.
 */
export function workerEnv(workspace) {
  return {
    PATH: MINIMAL_PATH,
    TMPDIR: workspace,
    HOME: workspace,
    LANG: "C",
    LC_ALL: "C",
  };
}

export function killGroup(child, signal) {
  try {
    process.kill(-child.pid, signal);
  } catch {
    try {
      child.kill(signal);
    } catch {
      /* already gone */
    }
  }
}

/**
 * Run one child process in its own process group, under a wall-clock budget, a
 * hard cap on captured output, kernel rlimits, and — when `supervise` is given —
 * a sampler that enforces resident memory and live process count for the group.
 * The child is started detached so that anything it spawns (the backend `clang`,
 * a compiled program's own children) is killed with it: killing only the direct
 * child would leave the rest of the tree running after a timeout or a
 * cancellation.
 *
 * Whatever stops the child first is recorded as the stop cause, so a report can
 * name the limit that fired instead of the one that happened to be observed
 * last: a program killed for memory cannot then be reported as a timeout.
 */
export function runToolchain({
  executable,
  args,
  cwd,
  timeoutMs,
  maxOutputBytes,
  signal,
  stdin = null,
  cpuTimeSec = null,
  fileSizeBlocks = null,
  addressSpaceKb = null,
  processCount = null,
  supervise = null,
  limitSupport = undefined,
  combinedOutput = false,
  directSpawn = false,
  statusPipe = false,
  env = undefined,
}) {
  return new Promise((resolve, reject) => {
    const startedAt = process.hrtime.bigint();
    const script = limitScript({ cpuTimeSec, fileSizeBlocks, addressSpaceKb, processCount, supported: limitSupport });
    // A wrapped program is exec'd by the shell, so its absence surfaces as exit
    // 127 instead of the `ENOENT` a caller needs to tell "your program is
    // missing" from "your program ran and returned 127". Checking first keeps
    // that distinction, which is what makes a missing toolchain a 503.
    if (script !== null && !directSpawn) {
      try {
        accessSync(executable, constants.X_OK);
      } catch (error) {
        reject(error);
        return;
      }
    }
    const stdio = [stdin === null ? "ignore" : "pipe", "pipe", "pipe"];
    if (statusPipe) stdio.push("pipe");
    let child;
    try {
      const wrapped = script !== null && !directSpawn;
      child = spawn(
        wrapped ? "/bin/sh" : executable,
        wrapped ? ["-c", script, executable, ...args] : args,
        {
          cwd,
          env: env ?? workerEnv(cwd),
          detached: true,
          stdio,
        },
      );
    } catch (error) {
      reject(error);
      return;
    }
    let setupError = null;
    if (statusPipe) {
      const pipe = child.stdio[3];
      pipe?.on("data", (chunk) => {
        setupError = (setupError ?? "") + chunk.toString("utf8");
      });
      pipe?.on("error", () => {});
    }
    if (stdin !== null) {
      child.stdin.on("error", () => {});
      child.stdin.end(stdin);
    }

    const stdout = [];
    const stderr = [];
    let stdoutBytes = 0;
    let stderrBytes = 0;
    let totalBytes = 0;
    let stdoutTruncated = false;
    let stderrTruncated = false;
    let stopCause = null;
    let settled = false;
    let killTimer = null;

    const finish = (payload) => {
      if (settled) return;
      settled = true;
      clearTimeout(timer);
      if (killTimer) clearTimeout(killTimer);
      signal?.removeEventListener?.("abort", onAbort);
      const watched = supervise === null ? { peakMemoryKb: null } : stopWatch();
      const durationMs = Number((process.hrtime.bigint() - startedAt) / 1_000_000n);
      resolve({
        ...payload,
        stdout: Buffer.concat(stdout).toString("utf8"),
        stderr: Buffer.concat(stderr).toString("utf8"),
        stdoutTruncated,
        stderrTruncated,
        stopCause,
        timedOut: stopCause === "wall",
        aborted: stopCause === "abort",
        outputExceeded: stopCause === "output",
        breach: stopCause === "memory" || stopCause === "process_count" ? stopCause : null,
        peakMemoryKb: watched.peakMemoryKb,
        setupError: setupError === null ? null : setupError.trim().slice(0, 500),
        durationMs,
      });
    };

    const stop = (cause) => {
      if (stopCause === null) stopCause = cause;
      if (killTimer !== null) return;
      killGroup(child, "SIGTERM");
      killTimer = setTimeout(() => {
        killGroup(child, "SIGKILL");
      }, 250);
      killTimer.unref?.();
    };

    const stopWatch =
      supervise === null
        ? null
        : watchGroup({
            pgid: child.pid,
            memoryBytes: supervise.memoryBytes ?? null,
            processCount: supervise.processCount ?? null,
            intervalMs: supervise.intervalMs,
            onBreach: (kind) => stop(kind),
          });

    const timer = setTimeout(() => stop("wall"), timeoutMs);
    timer.unref?.();

    const onAbort = () => stop("abort");
    signal?.addEventListener?.("abort", onAbort, { once: true });

    // `combinedOutput` spends one budget across both streams, which is what the
    // contract promises for `run`; the compile path keeps a budget per stream so
    // that a chatty backend cannot starve the diagnostics it is reporting.
    const capture = (chunk, sink, which) => {
      const used = combinedOutput ? totalBytes : which === "stdout" ? stdoutBytes : stderrBytes;
      const markTruncated = () => {
        if (which === "stdout") stdoutTruncated = true;
        else stderrTruncated = true;
      };
      if (used >= maxOutputBytes) {
        markTruncated();
        return;
      }
      const room = maxOutputBytes - used;
      const take = Math.min(chunk.length, room);
      sink.push(chunk.subarray(0, take));
      if (combinedOutput) totalBytes += take;
      else if (which === "stdout") stdoutBytes += take;
      else stderrBytes += take;
      if (take < chunk.length) {
        markTruncated();
        stop("output");
      }
    };

    child.stdout.on("data", (chunk) => capture(chunk, stdout, "stdout"));
    child.stderr.on("data", (chunk) => capture(chunk, stderr, "stderr"));

    child.on("error", (error) => {
      if (settled) return;
      settled = true;
      clearTimeout(timer);
      if (killTimer) clearTimeout(killTimer);
      if (supervise !== null) stopWatch();
      reject(error);
    });

    child.on("close", (code, signalName) => {
      finish({ code, signal: signalName });
    });
  });
}
