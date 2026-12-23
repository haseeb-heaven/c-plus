import { execFileSync } from "node:child_process";

const SHELL = "/bin/sh";

/**
 * `ulimit` is the only per-process limit interface Node can reach without
 * native code, and it is not uniform across the hosts this service runs on:
 * darwin's `/bin/sh` accepts `-v` and silently ignores it (`setrlimit(RLIMIT_AS)`
 * itself returns EINVAL there), and a Linux `/bin/sh` may be dash, which does
 * not implement every keyword bash does. So each keyword is probed, and a limit
 * is reported as enforced only where the probe proved this host applies it.
 */
const PROBES = {
  core: { keyword: "-c", value: 0 },
  cpu_time: { keyword: "-t", value: 3 },
  address_space: { keyword: "-v", value: 65536 },
  process_count: { keyword: "-u", value: 64 },
  file_size: { keyword: "-f", value: 1024 },
};

let cached = null;

/**
 * The kernel limits this host's shell actually applies. The first call shells
 * out once per keyword; the answer cannot change while the process runs, so it
 * is cached.
 */
export function shellLimits(probe = probeLimits) {
  if (cached === null) cached = probe();
  return cached;
}

function probeLimits() {
  const supported = new Set();
  for (const [name, { keyword, value }] of Object.entries(PROBES)) {
    if (canSet(keyword, value)) supported.add(name);
  }
  return supported;
}

/**
 * A keyword counts as supported only when the shell accepts the assignment *and*
 * reports the value back. Accepting alone is not evidence: `sh -c 'ulimit -v
 * 65536'` exits 0 on darwin and changes nothing, and a host whose hard limit is
 * already below the probe value refuses the assignment.
 *
 * `shell` is a parameter so the failure path — a shell that cannot be executed
 * at all — is reachable from a test rather than argued from reading.
 */
export function canSet(keyword, value, shell = SHELL) {
  try {
    const out = execFileSync(shell, ["-c", `ulimit ${keyword} ${value} 2>/dev/null && ulimit ${keyword} 2>/dev/null`], {
      encoding: "utf8",
      timeout: 5000,
    });
    return out.trim() === String(value);
  } catch {
    return false;
  }
}

/**
 * The script that applies the limits and then becomes the child. Values are
 * integers computed by this service and the program travels as positional
 * parameters, so no request-controlled text is parsed by the shell: `exec "$0"
 * "$@"` cannot re-split or expand it. A refused `ulimit` is silenced rather than
 * fatal, because turning "this host cannot cap address space" into a failed run
 * would report a resource limit as a program failure; which limits were applied
 * is reported per response instead.
 */
export function limitScript({ cpuTimeSec, fileSizeBlocks, addressSpaceKb, processCount, supported = shellLimits() }) {
  const parts = [];
  if (supported.has("core")) parts.push("ulimit -c 0 2>/dev/null");
  const set = (name, keyword, value) => {
    if (value === null || !supported.has(name)) return;
    parts.push(`ulimit ${keyword} ${value} 2>/dev/null`);
  };
  set("cpu_time", "-t", cpuTimeSec);
  set("address_space", "-v", addressSpaceKb);
  set("process_count", "-u", processCount);
  set("file_size", "-f", fileSizeBlocks);
  if (parts.length === 0) return null;
  parts.push('exec "$0" "$@"');
  return parts.join("; ");
}

/** The limit names to report as applied by the kernel on this host. */
export function kernelLimitNames(supported = shellLimits()) {
  return Object.keys(PROBES).filter((name) => supported.has(name));
}
