# C+ CLI tools ported from Blood

C+ ports of the [Blood](https://github.com/anomalyco/blood) CLI suite. Each port
is its own self-contained `.cp` program with a README, binary and differential
test suite in its own folder:

| Tool | Source | Binary | Blood version |
|---|---|---|---|
| bawk | `app/bawk/bawk.cp` | `build/app/bawk-rel` | bawk 0.1.3 |
| bjq | `app/bjq/bjq.cp` | `build/app/bjq-rel` | bjq 0.1.2 |
| blood-tools | `app/blood-tools/blood_tools.cp` | `build/app/blood-tools-rel` | blood-tools 0.2.1 |
| bgrep | `app/bgrep/bgrep.cp` | `build/app/bgrep` | bgrep 0.1.9 |
| bfd | `app/bfd/bfd.cp` | `build/app/bfd` | bfd 0.1.5 |
| bdu | `app/bdu/bdu.cp` | `build/app/bdu` | bdu 0.1.3 |

## Build, test, run

```sh
app/build.sh                      # builds build/app/{bgrep,bfd,bdu} from build/c+
app/run.sh                        # build + end-to-end tests for bgrep/bfd/bdu
sh app/tests/run_cli_tests.sh     # end-to-end tests for bgrep/bfd/bdu
sh app/coverage.sh                # LLVM line coverage over the bgrep/bfd/bdu e2e suite
```

The per-tool suites (bawk, bjq, blood-tools) and the shared coverage script live
in `app/tests/`:

```sh
nice -n 10 ./build/c+ build app/bawk/bawk.cp --release --default --no-werror \
    --sanitize=none -I. -o build/app/bawk-rel
nice -n 10 ./build/c+ build app/bjq/bjq.cp --release --default --no-werror \
    --sanitize=none -I. -o build/app/bjq-rel
nice -n 10 ./build/c+ build app/blood-tools/blood_tools.cp --release --default \
    --no-werror --sanitize=none -I. -Iapp/blood-tools \
    -o build/app/blood-tools-rel

python3 app/tests/bawk_test.py
python3 app/tests/bjq_test.py
python3 app/tests/blood_tools_test.py
python3 app/tests/coverage.py --source app/bawk/bawk.cp \
    --test-script app/tests/bawk_test.py --env-var BAWK_BIN --scope app/bawk
```

The tools are emitted as standalone binaries linked against the C+ runtime.

## bgrep, bfd, bdu

C+ implementations of Blood's `bgrep` (0.1.9), `bfd` (0.1.5), and `bdu`
(0.1.3). They cover the non-interactive feature set of each tool, match the
Blood binaries on overlapping workloads, and fail with exit code 2 on flags
that are not implemented instead of silently ignoring them.

### Supported flags

#### bgrep (`bgrep 0.1.9`)

- Patterns: positional pattern, `-e/--regexp` (repeatable), `-f/--file`
  (repeatable), `-F/--fixed-strings`, `-i/--ignore-case`,
  `-S/--smart-case`, `-s/--case-sensitive`, `-w/--word-regexp`,
  `-x/--line-regexp`, `-v/--invert-match`.
- Output: `-n/--line-number`, `-N/--no-line-number`, `-H/--with-filename`,
  `-I/--no-filename`, `-c/--count`, `-l/--files-with-matches`,
  `--files-without-match`, `-o/--only-matching`, `--column`, `--vimgrep`,
  `-A/--after-context`, `-B/--before-context`, `-C/--context`,
  `-m/--max-count`, `-q/--quiet`, `--no-heading`.
- Files: `--files`, `--hidden`, `-u/--unrestricted`, `--no-ignore`, `-t/--type`,
  `-T/--type-not`, `-g/--glob`, `--type-list`, `-a/--text` (binary files),
  stdin when no path is supplied.
- Unsupported and rejected with exit 2: `--json`, `--replace`, `--zip`, `-U`,
  `-P`, heading/color/TUI controls, and any other flag not listed above.

#### bfd (`bfd 0.1.5`)

- Matching: regex by default with a literal fast path, `--exact`,
  `--regex`, `--literal`, `-F/--fixed-strings`, `-i/--case-insensitive`,
  `-s/--case-sensitive`, `-g/--glob`, `-p/--full-path`.
- Filters: `-e/--extension` (repeatable, leading dot optional), `-t/--type`
  (`f/file`, `d/dir/directory`, `l/symlink`, `x/executable`, `e/empty`,
  `s/socket`, `p/pipe/fifo`, `b/block-device`, `c/char-device`),
  `-S/--size` (repeatable; `50b`, `+1k`, `-2m`, exact when unsigned),
  `--changed-within` / `--changed-before` (`Ns`, `Nmin`, `Nh`, `Nd`, `Nw`,
  `Nmo`, `Ny`), `-E/--exclude`, `--min-depth`, `--max-depth`,
  `--exact-depth`, `-H/--hidden`, `-u/--unrestricted`,
  `-I/--no-ignore`, `.gitignore` handling, `-L/--dereference`,
  `--no-follow`.
- Output: `-0/--print0`, `-a/--absolute-path`, `--relative-path`, `-1`,
  `--max-results`, `-q/--quiet`, `--has-results`, `--show-errors`,
  `-j/--threads` (accepted; traversal is single-threaded), `-h/--help`,
  `-V/--version`.
- Unsupported flags exit 2 with a message.

#### bdu (`bdu 0.1.3`)

- Sizes and totals: `-a/--apparent`, `-b` (apparent bytes, block size 1),
  `-k`, `-m`, `-B/--block-size`, `-s/--summarize`, `-c/--total`,
  `-S/--separate-dirs`, `--inodes`, `--time`, `-h/--human-readable`,
  `--si`.
- Filtering and traversal: `-d/--max-depth`, `--min-bytes`, `-t` (threshold,
  signed), `-E/--exclude`, `-l/--count-links`, `-H/--dereference-args`,
  `-L/--dereference`, `-P/--no-dereference-args`, `-x/--one-file-system`,
  `--exclude-caches`, `--exclude-kernfs`, `-r/--read-only`, `--no-tui`,
  `-j/--threads` (accepted; scanning is single-threaded).
- Output: default ranked view, `--flat`, `--json`, `--paths-only`,
  `-0/--print0` (with `--paths-only`), `--top`, `--sort size|name|count`,
  `-h/--help`, `-V/--version`.
- Unsupported and rejected with exit 2: `--tree`, `--by-ext`,
  `-o/--export-json`, `-f/--import-file`.

### C+ features used

- All three tools are written as C+ classes with constructors and member
  methods, built with the workspace `c+` driver: `GrepMatcher`, `GrepRunner`,
  `GrepOutput`, `GrepOptions`, `GrepSlot` (bgrep); `BfdOptions`, `BfdMatcher`,
  `BfdFinder` (bfd); `BduOptions`, `BduScanner`, `EntryTable`, `InodeSet`
  (bdu).
- Shared helpers live in [cli_common.hp](cli_common.hp): `StrVec`, `SizeVec`,
  `ByteBuf`, and `IgnoreRules` are C+ classes with constructors that
  initialize their fields explicitly; `cli_parse_size`, `cli_parse_ulong`,
  `cli_glob_match`, `cli_human_iec`, `cli_join_path`, and path/error helpers
  are shared functions.
- Resource ownership is explicit and freed on every path: POSIX regex objects
  are released with `regfree`, directory handles with `closedir`, files with
  `fclose`, and heap buffers are released before early returns. Unsafe APIs
  are wrapped with bounds-checked path joins and allocation failure checks.
- Note: C+ does not implicitly run member-field constructors for class fields
  in this compiler version, so containing constructors call `init()` /
  `reset()` explicitly.

### Tests and coverage

`app/tests/run_cli_tests.sh` is an end-to-end suite of 323 checks over a
real fixture tree (hidden files, ignore rules, symlinks, hardlinks, FIFOs,
Unix sockets, empty files and directories, binary data, symlink loops, long
lines/options, permission failures, dangling links, and sparse-size units). It
checks exact stdout bytes, sorted output, exit codes, and error messages.

`app/coverage.sh` builds LLVM-instrumented binaries and runs the full e2e
suite. The C+ lowering rewrites classes/methods, so the report aligns lowered
lines back to the original source and unions coverage across all three tools.
Measured line coverage:

```
app/bdu/bdu.cp                     868/891   97.42%
app/bfd/bfd.cp                     600/616   97.40%
app/bgrep/bgrep.cp                 840/877   95.78%
app/cli_common.hp                  314/350   89.71%
TOTAL raw measured                2622/2734  95.90%
REACHABLE (after exclusions)      2622/2622 100.00%
```

The 112 excluded lines are individually listed by the coverage script with
reasons: allocation/overflow failure branches, defensive internal guards,
path-too-long joins, filesystem-race stat failures, system-specific mount /
kernfs checks, and I/O-failure returns whose behavior is exercised with
closed stdout. The script exits nonzero if any non-excluded line is uncovered
and reports the raw measured percentage separately from the reachable total.

### Blood parity and benchmark

Verified against the prebuilt Blood binaries on the shared benchmark corpus
(`~/.capy/work/cli-corpus`) and on overlapping fixture cases: sorted
`bgrep --no-heading -n -F needle_7f3a tree` output is byte-identical to Blood,
`bfd` matches Blood's benchmark digest (`0a5670dd...`), and `bdu --apparent -s
tree` agreed (`10465 tree`), with JSON/paths-only/`-0`/GNU modes checked on the
fixture.

Benchmark run with the `benchmarks/cli` harness (`--repeats 11`) on this
machine:

| tool | Blood median | C+ median | expected digest |
|------|-------------:|----------:|-----------------|
| bfd  | 3.98 ms | 7.27 ms | PASS |
| bdu  | 3.51 ms | 7.30 ms | PASS |
| bgrep | 8.84 ms | 211.92 ms | PASS |

The bgrep expected digest in `benchmarks/cli/expected.json` was corrected to
the digest both Blood and the C+ port produce (`f50f56b5...`). The bgrep C+
port is slower than Blood because its regex/literal matching takes the generic
C+ scanning path rather than Blood's optimized matcher; correctness digests
match. Workloads are small, so process startup dominates bfd/bdu medians.

### Known differences from Blood

- No interactive TUI, colors, headings, JSON streaming/replace/zip modes, or
  import/export formats (flags rejected explicitly).
- bfd traversal and bdu scanning are single-threaded even when `-j` is
  accepted; results and flags are otherwise equivalent.
- bfd directory apparent sizes are reported as 0 for `--apparent` to match
  Blood, and hardlinks are counted on first encounter.
- Ignore rules cover repository-style `.gitignore` files present in the
  walked tree; there is no global gitignore or config-file discovery.

## bawk, bjq, blood-tools: binary size and speed (measured 2026-12-24, macOS arm64)

Machine: MacBook Pro, Apple M2 (8 cores), 8 GiB RAM, macOS 27.2.1,
shared with other agents (load average ~8 during the final run).

| Tool | C+ bytes | Blood bytes | Size ratio (C+/Blood) | C+ median ms | Blood median ms | Time ratio (C+/Blood) |
|---|---:|---:|---:|---:|---:|---:|
| bawk | 291,256 | 1,332,672 | 0.22× (4.6× smaller) | 54.32 | 14.40 | 3.77× (C+ slower) |
| bjq | 291,064 | 3,020,928 | 0.10× (10.4× smaller) | 40.06 | 23.50 | 1.70× (C+ slower) |
| blood-tools | 273,424 | 369,648 | 0.74× (1.4× smaller) | 3.30 | 42.26 | 0.08× (12.8× faster) |
| bgrep | — | 4,004,480 | — | — | 8.26 | — |
| bfd | — | 1,599,088 | — | — | 4.04 | — |
| bdu | — | 1,351,088 | — | — | 3.73 | — |

- C+ binary sizes come from `stat -f '%z'` on the binaries built from the commands
  above. Blood sizes are the published `macos-arm64` release binaries.
- C+ medians are from `--repeats 11` on the checked-in corpus; every run verifies
  the output SHA-256 against `benchmarks/cli/expected.json` (`PASS`).
- Blood medians for bawk/bjq/blood-tools are from the same machine and same
  11-repeat run. The committed baseline in
  `benchmarks/cli/baseline/blood-macos-arm64.tsv` (15.03 / 24.43 / 35.57 ms)
  agrees within run-to-run noise; `blood-tools` is the noisiest because its
  workload writes shim files.
- `bgrep`/`bfd`/`bdu` show only the committed Blood baseline medians here; their
  C+ benchmark results are in the bgrep/bfd/bdu section above.

**Caveat:** these workloads run in milliseconds, so process start-up and dynamic
loading dominate a large share of each number. A difference of a few
milliseconds is start-up overhead, not scanning speed; both sides pay the same
cost, so the ratios are still like-for-like. The C+ ports are deliberately
small and startup-dominated; `blood-tools` shows the largest gap because the
Blood binary is a larger general-purpose runtime while the C+ shim generator is
a single static program.

### Exact commands

```sh
python3 benchmarks/cli/gen_corpus.py benchmarks/cli/out/corpus
cd benchmarks/cli
python3 measure.py --binary "$PWD/../../build/app/bawk-rel" --tool bawk \
    --repeats 11 --corpus out/corpus --expect expected.json --label "c+ bawk"
python3 measure.py --binary "$HOME/.capy/work/blood-bin/bawk-0.1.3/bawk" --tool bawk \
    --repeats 11 --corpus out/corpus --expect expected.json --label "blood bawk"
```

`--binary` must be an absolute path.
