# MIGRATION250 — end-to-end aggregate gate

Owner: issue #250 migration, part H (aggregation only).
Entry point: `sh tests/stdlib_migration/run_all.sh`.

This page describes the single aggregate E2E gate for the stdlib migration. It
runs the six sibling migration gates and reports one canonical line:

    MIGRATION250 <cases> <pass> <fail>

The aggregate does not re-implement any sibling check. It only discovers a
sibling runner, bounds its execution, interprets its canonical record and exit
status, and sums the reported counts. It never infers a pass from a build or
from the mere presence of a file.

## The six gates

| Gate | What it covers |
|---|---|
| `checked_string` | Checked/bounded string APIs: capacity, null termination, truncation and bounds behaviour under migration. |
| `modern_string` | The modern string layer replacing legacy string handling: construction, assignment, conversion and ownership paths. |
| `containers_json` | Container interoperation with JSON: serialisation/deserialisation round trips and container invariants across the migration boundary. |
| `checked_crt` | Checked CRT / safe-CRT entry points and their migrated wrappers: argument validation, error reporting and buffer contracts. |
| `modern_datastack` | The modern data-stack layer: allocation, lifetime and data-structure paths used by the migrated library. |
| `name_collision` | Migration symbol hygiene: no colliding or shadowed names introduced by the new APIs, including ABI-visible declarations. |

Each sibling gate owns its own cases and its own definition of what a case
means. The aggregate treats those cases as data: it validates the record shape
and arithmetic but does not reinterpret individual results.

## Runner contract

For each gate the aggregate looks, in order, for:

1. `tests/stdlib_migration/<gate>/run.sh`
2. `tests/stdlib_migration/<gate>/run_all.sh`
3. `tests/stdlib_migration/run_<gate>.sh`
4. `tests/stdlib_migration/<gate>.sh`

A runner is executed from the repository root under
`timeout -k 10 600` (a timeout is a failure, never a pass). The environment
is fixed: `PATH=/usr/bin:/bin:/usr/sbin:/sbin:/opt/homebrew/bin:/usr/local/bin`,
`CPLUS_CLANG=/usr/bin/clang`, `LC_ALL=C`. Full stdout/stderr is retained in
`build/stdlib_migration/<gate>.log`.

The authoritative record is the **last** line containing `MIGRATION250` that
ends in three non-negative integers. Any prefix (e.g. `final=`) is stripped.
Both `MIGRATION250_CHECKED_STRING 12 12 0` and
`MIGRATION250 checked_string 12 12 0` are accepted; the last three fields are
`cases pass fail`. The aggregate requires `pass + fail == cases` and
`cases > 0`.

If a gate emits no canonical record, it is counted as **one gate-level case**
whose pass/fail is decided only by its exit status, and a `NO_SUMMARY` line is
printed. This keeps partial/older gates useful without fabricating per-case
counts.

## Failure semantics (fail closed)

- A missing runner prints `NOT_TESTED <gate> ...`, adds nothing to the totals,
  and makes the aggregate exit non-zero. A missing gate is never a pass and
  never silently reduces the gate set.
- A non-zero gate exit, `fail > 0`, a malformed record, or `cases == 0` is a
  failure; the last five log lines are echoed to stderr for triage.
- Exit `0` only when all six gates were found and every counted case passed.
  Exit `1` on any missing, failing, malformed or zero-case gate. If `timeout`
  is unavailable the aggregate exits `1` rather than run unbounded.
- `MIGRATION250 0 0 0` is never a success: with no gates found the aggregate
  still exits `1`.

Example (all gates present and passing):

    migration250 aggregate: gates=6 timeout=600s PATH=...
    gate                   cases    pass   fail status
    checked_string            12      12      0 OK
    ...
    TOTAL                     47      47      0 OK

    MIGRATION250 47 47 0
    migration250: found=6/6 not_tested=0 hard_fail=0 logs=build/stdlib_migration/<gate>.log

## Scope

This gate reports on host-local, bounded migration suites at one revision. It
is not a proof of memory safety, ABI compatibility or production readiness,
and a passing aggregate does not imply any live-game or deployment result.
