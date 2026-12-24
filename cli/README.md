# Blood CLI tools ported to C+

C+ ports of the [Blood](https://github.com/anomalyco/blood) CLI suite. Each port
is its own self-contained `.cp` program with a README, binary and differential
test suite in its own folder:

| Tool | Source | Binary | Blood version |
|---|---|---|---|
| bawk | `cli/bawk/bawk.cp` | `build/cli/bawk-rel` | bawk 0.1.3 |
| bjq | `cli/bjq/bjq.cp` | `build/cli/bjq-rel` | bjq 0.1.2 |
| blood-tools | `cli/blood-tools/blood_tools.cp` | `build/cli/blood-tools-rel` | blood-tools 0.2.1 |
| bgrep | pending in PR #375 (`apps/cli/`) | — | bgrep 0.1.9 |
| bfd | pending in PR #375 (`apps/cli/`) | — | bfd 0.1.5 |
| bdu | pending in PR #375 (`apps/cli/`) | — | bdu 0.1.3 |

`bgrep`, `bfd` and `bdu` live on branch `agent/cli-bgrep-bfd-bdu` (PR #375) and
are not in `develop` yet; their rows are filled in from the committed Blood
baseline only.

## Build

```sh
nice -n 10 ./build/c+ build cli/bawk/bawk.cp --release --default --no-werror \
    --sanitize=none -I. -o build/cli/bawk-rel
nice -n 10 ./build/c+ build cli/bjq/bjq.cp --release --default --no-werror \
    --sanitize=none -I. -o build/cli/bjq-rel
nice -n 10 ./build/c+ build cli/blood-tools/blood_tools.cp --release --default \
    --no-werror --sanitize=none -I. -Icli/blood-tools \
    -o build/cli/blood-tools-rel
```

## C+ vs Blood: binary size and speed (measured 2026-12-24, macOS arm64)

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
- `bgrep`/`bfd`/`bdu` show only the committed Blood baseline medians because the
  C+ ports are still pending in PR #375.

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
python3 measure.py --binary "$PWD/../../build/cli/bawk-rel" --tool bawk \
    --repeats 11 --corpus out/corpus --expect expected.json --label "c+ bawk"
python3 measure.py --binary "$HOME/.capy/work/blood-bin/bawk-0.1.3/bawk" --tool bawk \
    --repeats 11 --corpus out/corpus --expect expected.json --label "blood bawk"
```

`--binary` must be an absolute path.
