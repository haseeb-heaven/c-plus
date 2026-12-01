# Benchmarks

Two kinds of measurements live here. Both build the same source three ways:
`c+ --release` with runtime checks, `c+ --release --legacy-c` without them, and
plain `clang -O2` on the lowered-equivalent C.

## Short microbenchmarks

`sh benchmarks/run_bench.sh [name-pattern]` builds every `benchmarks/*.c`,
runs it five times, and reports the median wall-clock time. These are useful
for isolating one runtime feature (allocation bookkeeping, bounds checks,
method lowering) but each test only lasts seconds.

## Long multi-phase workload

`python3 benchmarks/run_complex_bench.py` runs `complex_workload.c`, a
multi-minute workload with four phases:

| Phase | Work measured |
|---|---|
| `matrix` | dense matrix arithmetic with explicit bounds-checked indexing |
| `hash` | many short-lived allocations linked into bucket chains |
| `sort` | `qsort` with a comparator over a large deterministic array |
| `arena` | bump allocation with repeated rewind cycles |

Each phase finishes with a deterministic checksum. The runner builds all
three variants, refuses to report timings unless every checksum matches, and
then records per-phase median nanoseconds, per-phase ratios against plain C,
and a total. This checksum gate prevents an optimizer that deletes work from
appearing as a speedup.

Configuration:

- `CPLUS_BENCH_SCALE` (default `100`) multiplies all phase work. The default
  takes several minutes for each C+ build; set `1` for a smoke test.
- `CPLUS_BENCH_RUNS` (default `1`) repeats each binary and reports medians.
- `CPLUS_BENCH_TIMEOUT` (default `1800` seconds) bounds each child process.
- `CPLUS_BIN` / `CPLUS_CLANG` select the compilers.

The detailed result is written to
`benchmarks/out/complex_benchmark.json`; the console table is a summary.

For a quick smoke check:

```sh
CPLUS_BENCH_SCALE=1 CPLUS_BENCH_RUNS=1 python3 benchmarks/run_complex_bench.py
```

## External toolchain comparisons

Trap-C has no published compiler or source, so it cannot be measured. Fil-C
is Linux-only; `sh tests/compiler/cross_compiler/run_filc_docker.sh` runs the
real upstream compiler in a Linux aarch64 container and writes its results to
`tests/compiler/cross_compiler/results/filc_docker_summary.json`.

## `v0.3.0-alpha` Measured Results (macOS arm64, verified)

Measured with `CPLUS_BENCH_RUNS=3 sh benchmarks/run_bench.sh` against `/usr/bin/clang -O2`:

| Benchmark | `c+ safe` | `c+ legacy` | `clang -O2` | Safe / C | Legacy / C |
|---|---:|---:|---:|---:|---:|
| `alloc_churn` | 0.2216 s | 0.4198 s | 0.0306 s | 7.25x | 13.73x |
| `bounds_sum` | 0.0757 s | 0.0296 s | 0.0300 s | 2.52x | 0.98x |
| `function_call` | 0.1190 s | 0.1174 s | 0.1173 s | 1.02x | 1.00x |
| `integer_compute` | 0.0962 s | 0.0950 s | 0.0947 s | 1.02x | 1.00x |
| `method_dispatch` | 0.1003 s | 0.0124 s | 0.0130 s | 7.73x | 0.96x |
| `parallel_scale` | 0.0196 s | 0.0207 s | 0.0201 s | 0.98x | 1.03x |
| `pointer_chase` | 0.1290 s | 0.0525 s | 0.0554 s | 2.33x | 0.95x |
| `raii_loop` | 0.0429 s | 0.0157 s | 0.0144 s | 2.98x | 1.09x |

Complex 6-phase checksum-verified workload (`CPLUS_BENCH_SCALE=5 CPLUS_BENCH_RUNS=3 python3 benchmarks/run_complex_bench.py`, identical checksums across all 3 variants):
- `matrix`: safe `2,583,840,000 ns` (`6.53x`), legacy `2,819,786,000 ns` (`7.12x`), clang `395,763,000 ns`
- `hash`: safe `551,000 ns` (`5.15x`), legacy `907,000 ns` (`8.48x`), clang `107,000 ns`
- `sort`: safe `99,000 ns` (`1.25x`), legacy `98,000 ns` (`1.24x`), clang `79,000 ns`
- `arena`: safe `29,696,000 ns` (`4.77x`), legacy `28,604,000 ns` (`4.59x`), clang `6,228,000 ns`
- `primes`: safe `61,000 ns` (`0.92x`), legacy `62,000 ns` (`0.94x`), clang `66,000 ns`
- `bubble`: safe `909,000 ns` (`7.77x`), legacy `1,000,000 ns` (`8.55x`), clang `117,000 ns`
- `TOTAL`: safe `2,615,122,000 ns` (`6.49x`), legacy `2,850,488,000 ns` (`7.08x`), clang `402,732,000 ns`

Hardened allocator (`benchmarks/stdlib/allocator/run.sh`, `--runs 11 --warmup 2 --seed 314159265`):
- `alloc`: raw `5.19 ns/op`, tracked `821.01 ns/op`, query `831.72 ns/op`
- `free`: raw `7.41 ns/op`, tracked `983.02 ns/op`, query `984.18 ns/op`
- `realloc`: raw `50.43 ns/op`, tracked `62.32 ns/op`, query `81.09 ns/op`
- `small`: raw `17.95 ns/op`, tracked `54.60 ns/op`, query `66.65 ns/op`
- `large`: raw `102.75 ns/op`, tracked `124.25 ns/op`, query `140.25 ns/op`
- `grow`: raw `491.27 ns/op`, tracked `513.41 ns/op`, query `525.06 ns/op`

Scoped datastack bump (`benchmarks/scoped_bump/run.sh` & `tests/memory_model/run.sh`):
- Bump allocation: `103 ns/op` vs checked heap `225 ns/op` (`BENCH_SCOPED 4 4 0`, `MEMORY_MODEL_TEST 3 3 0`).
