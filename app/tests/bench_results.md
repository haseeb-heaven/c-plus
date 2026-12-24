# CLI port verification evidence

Raw results behind the numbers in [app/README.md](../README.md). All rows below
were produced by commands run in this repository at commit `600db1fb` on
2026-12-24 (UTC) on the machine described in each section.

## Differential results against the Blood reference binaries

Reference binaries: `~/.capy/work/blood-bin/<tool>-<version>/<tool>` (Blood
`macos-arm64` release archives, versions listed in
`benchmarks/cli/baseline/versions.txt`). The C+ binaries were built by
`app/build.sh` with `--release --default --no-werror --sanitize=none`.

```sh
sh app/tests/run_all.sh   # builds all six ports, then runs the four suites

BAWK_BIN="$PWD/build/app/bawk-rel" \
BAWK_BLOOD="$HOME/.capy/work/blood-bin/bawk-0.1.3/bawk" \
    python3 app/tests/bawk_differential.py

BJQ_BIN="$PWD/build/app/bjq-rel" \
BJQ_BLOOD="$HOME/.capy/work/blood-bin/bjq-0.1.2/bjq" \
    python3 app/tests/bjq_differential.py

BLOOD_TOOLS_BIN="$PWD/build/app/blood-tools-rel" \
BLOOD_TOOLS_BLOOD="$HOME/.capy/work/blood-bin/blood-tools-0.2.1/blood-tools" \
    python3 app/tests/blood_tools_differential.py
```

| Tool | Differential cases | Stdout bytes + exit code matched | Output |
|---|---:|---:|---|
| bawk | 48 | 48 | `bawk differential: 48 matched, 0 differed` (exit 0) |
| bjq | 94 | 94 | `bjq differential: 94 matched, 0 differed` (exit 0) |
| blood-tools | 26 | 26 | `blood-tools differential: 26 matched, 0 differed` (exit 0) |
| bgrep | 1 (benchmark workload) | 1 | digest `f50f56b5...` matched Blood, exit 0 |
| bfd | 1 (benchmark workload) | 1 | digest `0a5670dd...` matched Blood, exit 0 |
| bdu | 1 (benchmark workload) | 1 | digest `79dbf964...` matched Blood, exit 0 |

Notes:

- `bawk_differential.py` also compares stderr on the error cases whose wording
  intentionally matches Blood; regex/grammar diagnostics are allowed to differ
  (their `stderr_must_match` flag is false).
- `bgrep`, `bfd` and `bdu` have no case-by-case differential script. Their
  Blood comparison is the benchmark workload below: both binaries produce the
  same stdout SHA-256 and exit 0. Probing additional flags showed two genuine
  behavioral differences not covered by the checked-in suite: Blood `bgrep`
  honors parent-repository ignore files outside the walked tree (the C+ port
  only reads ignore rules inside the walked tree), and path rendering differs
  in some modes (`bgrep --files` prints `alpha.txt` in Blood vs `./alpha.txt`
  in C+; `bfd --type f alpha .` prints `./alpha.txt` in Blood vs `alpha.txt`
  in C+).
- The Blood reference binaries are present on this machine for all six tools.

## Benchmark: C+ vs Blood (same corpus, same workload)

Machine: MacBook Pro, Apple M2 (8 cores), 8 GiB RAM, macOS 27.2.1
(`Darwin arm64`), shared with other agents; load average 3.4-4.6 during the
runs.

Corpus: generated fresh with `python3 benchmarks/cli/gen_corpus.py
"$HOME/.capy/work/cli-corpus"` (deterministic, fixed seed `0xC0FFEE`, 24 MB).
It is generated outside the repository on purpose: inside
`benchmarks/cli/out/` the repository `.gitignore` entry `benchmarks/**/*.log`
makes Blood skip the `*.log` files while the C+ `bgrep` does not read parent
ignore files, so the two binaries would not see the same input set.

Method:

- One warm-up pass per binary and workload (`--repeats 1`, unrecorded), then
  11 measured repeats (`--repeats 11`). Every repeat is a real end-to-end
  process run over the fixed corpus; stdout is captured to a file and its
  SHA-256 is compared with `benchmarks/cli/expected.json`, so a binary that
  skips work fails (`DIGEST-MISMATCH`) instead of timing fast.
- `bgrep` and `bfd` walk in parallel and their line order changes between
  runs; their digest is over sorted lines. Exit code non-zero is a failure.
- C+ build mode: `--release --default --no-werror --sanitize=none`
  (`--release` is `-O2` with runtime safety checks kept on; the driver's
  default `--debug` build is `-O0` and was **not** used for these numbers).
- Blood binaries are the prebuilt `macos-arm64` release archives.

### Raw C+ results (`/tmp/bench_cplus11.tsv`)

| tool | label | platform | repeats | median_ms | min_ms | max_ms | spread_ms | spread_pct | sha256 | status |
|---|---|---|---:|---:|---:|---:|---:|---:|---|---|
| bawk | c+ bawk release | Darwin arm64 | 11 | 55.53 | 54.69 | 56.98 | 2.29 | 4.1 | 043784dc28de28af | PASS |
| bjq | c+ bjq release | Darwin arm64 | 11 | 42.46 | 40.86 | 48.95 | 8.10 | 19.1 | a4ee6a1fdddf3593 | PASS |
| blood-tools | c+ blood-tools release | Darwin arm64 | 11 | 3.51 | 3.36 | 4.06 | 0.69 | 19.7 | 3196f2b090498c27 | PASS |
| bgrep | c+ bgrep release | Darwin arm64 | 11 | 83.93 | 82.86 | 94.37 | 11.50 | 13.7 | f50f56b55cc2d65b | PASS |
| bfd | c+ bfd release | Darwin arm64 | 11 | 4.14 | 3.95 | 5.14 | 1.19 | 28.9 | 0a5670dd3704fa1d | PASS |
| bdu | c+ bdu release | Darwin arm64 | 11 | 3.99 | 3.75 | 5.33 | 1.59 | 39.7 | 79dbf964ea5b9466 | PASS |

### Raw Blood results (`/tmp/bench_blood11.tsv`)

| tool | label | platform | repeats | median_ms | min_ms | max_ms | spread_ms | spread_pct | sha256 | status |
|---|---|---|---:|---:|---:|---:|---:|---:|---|---|
| bawk | blood bawk | Darwin arm64 | 11 | 14.20 | 13.95 | 14.94 | 0.99 | 7.0 | 043784dc28de28af | PASS |
| bjq | blood bjq | Darwin arm64 | 11 | 23.53 | 23.20 | 24.12 | 0.92 | 3.9 | a4ee6a1fdddf3593 | PASS |
| blood-tools | blood blood-tools | Darwin arm64 | 11 | 45.89 | 38.89 | 50.20 | 11.31 | 24.6 | 3196f2b090498c27 | PASS |
| bgrep | blood bgrep | Darwin arm64 | 11 | 8.46 | 7.58 | 9.85 | 2.26 | 26.8 | f50f56b55cc2d65b | PASS |
| bfd | blood bfd | Darwin arm64 | 11 | 3.72 | 3.40 | 4.30 | 0.90 | 24.2 | 0a5670dd3704fa1d | PASS |
| bdu | blood bdu | Darwin arm64 | 11 | 4.71 | 4.11 | 7.07 | 2.96 | 62.8 | 79dbf964ea5b9466 | PASS |

### Derived comparison and binary sizes

| Tool | C+ median ms | Blood median ms | C+ / Blood time | C+ bytes | Blood bytes | C+ / Blood size |
|---|---:|---:|---:|---:|---:|---:|
| bawk | 55.53 | 14.20 | 3.91x (C+ slower) | 291,320 | 1,332,672 | 0.22x |
| bjq | 42.46 | 23.53 | 1.80x (C+ slower) | 291,112 | 3,020,928 | 0.10x |
| blood-tools | 3.51 | 45.89 | 0.08x (C+ 13.1x faster) | 273,488 | 369,648 | 0.74x |
| bgrep | 83.93 | 8.46 | 9.92x (C+ slower) | 111,256 | 4,004,480 | 0.03x |
| bfd | 4.14 | 3.72 | 1.11x (C+ slower) | 109,936 | 1,599,088 | 0.07x |
| bdu | 3.99 | 4.71 | 0.85x (C+ 1.18x faster) | 126,192 | 1,351,088 | 0.09x |

C+ sizes are `stat -f '%z'` on the binaries in `build/app/`; Blood sizes are
the published `macos-arm64` release binaries (same values as
`benchmarks/cli/baseline/versions.txt`).

Caveats: bfd, bdu and blood-tools run in 3-46 ms, so process start-up and
dynamic loading are a large share of those medians; spread on the 3-5 ms
workloads is up to 40-60% (bdu Blood 62.8%, C+ bdu 39.7%), so differences of
a millisecond or two there are noise. `bgrep` (10x) and `bawk` (3.9x) are real
throughput differences on this corpus; `blood-tools` is faster in C+ because it
is a single-purpose shim generator while the Blood binary is a larger runtime.
