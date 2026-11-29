# SafeCRT checked I/O bounds contract (`bmax`)

Status: **normative for `cplus_fread_s` / `cplus_fwrite_s` and their
`*_checked` siblings**. This note resolves the conflict between the issue #191
regressions (hard refusal) and older fixtures that expected Annex K style
silent short I/O.

## Chosen contract

`bmax` is a **hard bound**, not a truncation target. For a request of
`size * count` bytes against a caller-declared `bmax`:

| Condition | Result |
|---|---|
| `size == 0`, `count == 0`, or NULL buffer/stream | return `0`, `errno = EINVAL` |
| `count > SIZE_MAX / size` | return `0`, `errno = EOVERFLOW` (distinct code) |
| `bmax`, `size`, or `count` above `RSIZE_MAX_MEM` | return `0`, `errno = EINVAL` |
| `count > bmax / size` (oversized) | return `0`, `errno = EINVAL` |
| `bmax` exceeds proven remaining heap capacity | return `0`, `errno = EINVAL` |
| `count <= bmax / size` | request proceeds; a short read/write is ordinary stream EOF, never clamping |

On every refusal the host stream is **not touched**: `fread_s`/`fwrite_s`
return `0`, the stream position is unchanged, and the destination buffer keeps
its previous contents. No `count = bmax / size` clamp is applied after the
guard; that code was unreachable and has been removed.

## Why refusal, not clamping

Annex K permits short I/O when the caller passes a `bmax` smaller than the real
object. That makes `bmax` look like a truncate-to length and hides a caller
bug: asking for 16 elements into an 8-byte bound silently performs a
half-transfer. Refusing with `errno = EINVAL` is strictly safer — it is loud,
atomic with respect to stream state, and consistent with the checked allocator's
capacity refusals. issue #191 pins this behaviour in
`tests/crt/unit/test_issue191_io_bounds.c` and
`test_issue191_io_churn_bounds.c`.

## Scope / ABI

No public signature, struct layout, or exported symbol changes. `bmax` keeps
its `size_t` Annex K parameter; only the documented result for oversized
requests changes. The hardened libc "plain" test adapter mirrors the same
refusal so `hundred_stdio` exercises one contract in both layers.

## Evidence

- `tests/crt/adversarial/test_io50_clamp_bmax.c`,
  `test_bugclass2_io_lifecycle.c`, `test_io50_loop100.c`, and
  `test_io50_null_args.c` — exact `errno`/return assertions for oversized,
  zero-bound, and exact-fit requests.
- `tests/crt/fuzz/f100_io_readwrite.c` — oversized request refuses with EINVAL.
- `tests/methods/hundred_stdio.c` cases 95/97 and
  `tests/methods/methods_stdio.c` — same contract in the method suites.
- `tests/family_gaps/stdio_checked.c` — same contract in the family suite.
- Runners: `sh tests/crt/run_all_crt.sh`, `sh tests/methods/run_hundred.sh`,
  `sh tests/methods/run_methods.sh`, `sh tests/family_gaps/run_family_tests.sh`.
