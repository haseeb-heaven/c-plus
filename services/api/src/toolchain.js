import { spawn } from "node:child_process";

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
 * POSIX `ulimit` is the only per-process limit Node can reach without native
 * code. The values below are integers computed by this module, and the program
 * and its arguments travel as positional parameters, so no request-controlled
 * text is ever parsed by the shell: `exec "$@"` cannot re-split or expand it.
 */
function limitScript({ cpuTimeSec, fileSizeBlocks }) {
  const parts = ["ulimit -c 0 2>/dev/null || true"];
  if (cpuTimeSec !== null) parts.push(`ulimit -t ${cpuTimeSec} 2>/dev/null || true`);
  if (fileSizeBlocks !== null) parts.push(`ulimit -f ${fileSizeBlocks} 2>/dev/null || true`);
  parts.push('exec "$0" "$@"');
  return parts.join("; ");
}

/**
 * Run one child process in its own process group, with a wall-clock budget, a
 * hard cap on captured output, and optional CPU/file-size rlimits. The child is
 * started detached so that anything it spawns (the backend `clang`, a compiled
 * program's own children) is killed with it: killing only the direct child
 * would leave the rest of the tree running after a timeout or a cancellation.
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
  combinedOutput = false,
}) {
  return new Promise((resolve, reject) => {
    const startedAt = process.hrtime.bigint();
    const limited = cpuTimeSec !== null || fileSizeBlocks !== null;
    let child;
    try {
      child = spawn(
        limited ? "/bin/sh" : executable,
        limited ? ["-c", limitScript({ cpuTimeSec, fileSizeBlocks }), executable, ...args] : args,
        {
          cwd,
          env: workerEnv(cwd),
          detached: true,
          stdio: [stdin === null ? "ignore" : "pipe", "pipe", "pipe"],
        },
      );
    } catch (error) {
      reject(error);
      return;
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
    let timedOut = false;
    let aborted = false;
    let outputExceeded = false;
    let settled = false;
    let killTimer = null;

    const finish = (payload) => {
      if (settled) return;
      settled = true;
      clearTimeout(timer);
      if (killTimer) clearTimeout(killTimer);
      signal?.removeEventListener?.("abort", onAbort);
      const durationMs = Number((process.hrtime.bigint() - startedAt) / 1_000_000n);
      resolve({
        ...payload,
        stdout: Buffer.concat(stdout).toString("utf8"),
        stderr: Buffer.concat(stderr).toString("utf8"),
        stdoutTruncated,
        stderrTruncated,
        timedOut,
        aborted,
        outputExceeded,
        durationMs,
      });
    };

    const stop = () => {
      killGroup(child, "SIGTERM");
      killTimer = setTimeout(() => {
        killGroup(child, "SIGKILL");
      }, 250);
      killTimer.unref?.();
    };

    const timer = setTimeout(() => {
      timedOut = true;
      stop();
    }, timeoutMs);
    timer.unref?.();

    const onAbort = () => {
      aborted = true;
      stop();
    };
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
        outputExceeded = true;
        stop();
      }
    };

    child.stdout.on("data", (chunk) => capture(chunk, stdout, "stdout"));
    child.stderr.on("data", (chunk) => capture(chunk, stderr, "stderr"));

    child.on("error", (error) => {
      if (settled) return;
      settled = true;
      clearTimeout(timer);
      if (killTimer) clearTimeout(killTimer);
      reject(error);
    });

    child.on("close", (code, signalName) => {
      finish({ code, signal: signalName });
    });
  });
}
