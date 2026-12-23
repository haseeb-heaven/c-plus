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

function killGroup(child, signal) {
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
 * Run the toolchain once, in its own process group, with a wall-clock budget and
 * a hard cap on captured output. The child is started detached so that the
 * backend compiler it spawns (a grandchild) is killed with it: killing only the
 * direct child would leave clang running after a timeout or a cancellation.
 */
export function runToolchain({ executable, args, cwd, timeoutMs, maxOutputBytes, signal }) {
  return new Promise((resolve, reject) => {
    const startedAt = process.hrtime.bigint();
    let child;
    try {
      child = spawn(executable, args, {
        cwd,
        env: workerEnv(cwd),
        detached: true,
        stdio: ["ignore", "pipe", "pipe"],
      });
    } catch (error) {
      reject(error);
      return;
    }

    const stdout = [];
    const stderr = [];
    let stdoutBytes = 0;
    let stderrBytes = 0;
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

    const capture = (chunk, sink, which) => {
      if (which === "stdout") {
        if (stdoutBytes >= maxOutputBytes) {
          stdoutTruncated = true;
          return;
        }
        const room = maxOutputBytes - stdoutBytes;
        if (chunk.length > room) {
          sink.push(chunk.subarray(0, room));
          stdoutBytes = maxOutputBytes;
          stdoutTruncated = true;
          outputExceeded = true;
          stop();
          return;
        }
        sink.push(chunk);
        stdoutBytes += chunk.length;
        return;
      }
      if (stderrBytes >= maxOutputBytes) {
        stderrTruncated = true;
        return;
      }
      const room = maxOutputBytes - stderrBytes;
      if (chunk.length > room) {
        sink.push(chunk.subarray(0, room));
        stderrBytes = maxOutputBytes;
        stderrTruncated = true;
        outputExceeded = true;
        stop();
        return;
      }
      sink.push(chunk);
      stderrBytes += chunk.length;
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
