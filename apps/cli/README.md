# C+ CLI ports: bgrep, bfd, bdu

C+ implementations of Blood's `bgrep` (0.1.9), `bfd` (0.1.5), and `bdu`
(0.1.3). They cover the non-interactive feature set of each tool, match the
Blood binaries on overlapping workloads, and fail with exit code 2 on flags
that are not implemented instead of silently ignoring them.

## Build, test, run

```sh
apps/cli/build.sh                 # builds build/cli/{bgrep,bfd,bdu} from build/c+
apps/cli/run.sh                   # build + end-to-end tests
sh apps/cli/tests/run_cli_tests.sh
sh apps/cli/coverage.sh           # LLVM line coverage over the e2e suite
```

The tools are emitted as standalone binaries linked against the C+ runtime.

## Supported flags

### bgrep (`bgrep 0.1.9`)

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

### bfd (`bfd 0.1.5`)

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

### bdu (`bdu 0.1.3`)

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

## C+ features used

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

## Tests and coverage

`apps/cli/tests/run_cli_tests.sh` is an end-to-end suite of 180 checks over a
real fixture tree (hidden files, ignore rules, symlinks, hardlinks, FIFOs,
Unix sockets, empty files and directories, binary data, symlink loops). It
checks exact stdout bytes, sorted output, exit codes, and error messages.

Measured line coverage from the coverage build over that suite:

```
apps/cli/bdu/bdu.cp               1056/1208  87.42%
apps/cli/bfd/bfd.cp                736/821   89.65%
apps/cli/bgrep/bgrep.cp           1080/1311  82.38%
apps/cli/cli_common.hp             357/501   71.26%
TOTAL                             3229/3841  84.07%
```

The remaining uncovered lines are mostly defensive allocation-failure,
path-length, and write-error branches, plus rare option combinations; the
exact uncovered line numbers are printed by `sh apps/cli/coverage.sh`.

## Blood parity and benchmark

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
| bfd  | 4.04 ms | 10.51 ms | PASS |
| bdu  | 3.73 ms | 10.03 ms | PASS |
| bgrep | 8.26 ms | n/a (digest mismatch, see below) | FAIL for both Blood and C+ |

Caveats: the workload is small, so process startup dominates the medians; and
the harness's `expected.json` bgrep digest does not match either the Blood
binary or the C+ port (`f50f56b5...` for both; the sorted output digest is
`6e8f8271...` for both). This is a harness expectation issue, not a behavior
difference between the two implementations.

## Known differences from Blood

- No interactive TUI, colors, headings, JSON streaming/replace/zip modes, or
  import/export formats (flags rejected explicitly).
- bfd traversal and bdu scanning are single-threaded even when `-j` is
  accepted; results and flags are otherwise equivalent.
- bfd directory apparent sizes are reported as 0 for `--apparent` to match
  Blood, and hardlinks are counted on first encounter.
- Ignore rules cover repository-style `.gitignore` files present in the
  walked tree; there is no global gitignore or config-file discovery.
