import { execFile } from "node:child_process";

const PS = "/bin/ps";
const GROUP_TABLE = process.platform === "linux" ? ["-A", "-L", "-o", "pgid=,rss="] : ["-A", "-o", "pgid=,rss="];
const UID_TABLE = ["-A", "-o", "uid="];
const MAX_TABLE_BYTES = 8 * 1024 * 1024;

function runPs(args) {
  return new Promise((resolve, reject) => {
    execFile(PS, args, { encoding: "utf8", maxBuffer: MAX_TABLE_BYTES }, (error, stdout) => {
      if (error) reject(error);
      else resolve(stdout);
    });
  });
}

/**
 * `ps -A -o pgid=,rss=` is the portable view of a live process group: darwin has
 * no `/proc`, and its `vsz` column is a per-process shared-region figure
 * (~488 GB for every process on the reference host), so resident size is the
 * only memory figure both hosts report in the same unit.
 */
export function parseGroupTable(text, pgid) {
  let count = 0;
  let residentBytes = 0;
  for (const line of text.split("\n")) {
    const match = /^\s*(\d+)\s+(\d+)\s*$/.exec(line);
    if (match === null || Number(match[1]) !== pgid) continue;
    count += 1;
    residentBytes += Number(match[2]) * 1024;
  }
  return { count, residentBytes };
}

/**
 * One sample of the program's process group. A failure to read the table is not
 * a limit breach: it means the supervisor learned nothing this tick, and the
 * caller keeps the kernel limits (and the wall clock) as the bound.
 */
export function sampleGroup(pgid, ps = runPs) {
  return ps(GROUP_TABLE).then(
    (text) => parseGroupTable(text, pgid),
    () => ({ count: 0, residentBytes: 0, readable: false }),
  );
}

/**
 * The number of processes the service user already has, which is what
 * `RLIMIT_NPROC` counts: the limit is per-UID, not per-process-group, so a fixed
 * value would either cap the whole session or cap nothing. Adding the budget to
 * the live count turns it into "this run may create this many more processes",
 * and `null` (unreadable) means no kernel process cap rather than a wrong one.
 */
export function countUserProcesses(uid = currentUid(), ps = runPs) {
  if (uid === null) return Promise.resolve(null);
  return ps(UID_TABLE).then(
    (text) => text.split("\n").filter((line) => Number(line.trim()) === uid).length,
    () => null,
  );
}

function currentUid() {
  return typeof process.getuid === "function" ? process.getuid() : null;
}

/**
 * Supervise a program's process group while it runs. Two limits are sampled
 * rather than set: resident memory, because no rlimit caps it on both hosts, and
 * live process count, because a per-UID `RLIMIT_NPROC` cannot express a
 * per-run group budget. Sampling is what lets the response *attribute* the stop
 * (`limit_kind: memory | process_count`) instead of guessing from a signal, and
 * `peakMemoryKb` is the measured peak the response reports.
 *
 * `stop()` returns the peak seen; it is the caller's job to stop the watch when
 * the child exits, so a finished run cannot keep sampling a recycled pid group.
 */
export function watchGroup({ pgid, memoryBytes = null, processCount = null, intervalMs, sampler = sampleGroup, onBreach }) {
  const state = { peakResidentBytes: 0, samples: 0 };
  let stopped = false;

  const tick = () => {
    if (stopped) return;
    sampler(pgid).then((sample) => {
      if (stopped) return;
      state.samples += 1;
      if (sample.residentBytes > state.peakResidentBytes) state.peakResidentBytes = sample.residentBytes;
      if (memoryBytes !== null && sample.residentBytes > memoryBytes) onBreach("memory", sample);
      else if (processCount !== null && sample.count > processCount) onBreach("process_count", sample);
    });
  };

  const timer = setInterval(tick, intervalMs);
  timer.unref?.();
  tick();

  return () => {
    stopped = true;
    clearInterval(timer);
    return { peakMemoryKb: state.samples === 0 ? null : Math.round(state.peakResidentBytes / 1024), samples: state.samples };
  };
}
