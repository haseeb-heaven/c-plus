# C+ STL extension status

Status record for the C+ STL extension gates. This document reports observed
evidence only: a gate is marked PASS/FAIL from its canonical record, and
NOT_TESTED when its runner is absent or it reports no test coverage. No result
here is inferred from source inspection or from a successful build.

Scope of this record: isolated worktree `stl_allgates`, base
`a0b44b5ef02e4eb884dd6376513ca90ce8df53f6`, verified 2026-11-29. The sibling
gate scripts are produced in separate worktrees and are **not present** in this
worktree at this base. Therefore every gate below is honestly NOT_TESTED here.
No stub gates were created to make the aggregate pass.

## Gate status table

| Gate | Expected runner | Canonical marker | Status in this worktree | Evidence / note |
| --- | --- | --- | --- | --- |
| policies | `tests/cplus_stl/run_policies.sh` | `CPLUS_STL_POLICIES <cases> <pass> <fail>` | NOT_TESTED | Runner absent at base `a0b44b5e`; aggregate prints `NOT_TESTED policies: no sibling runner found`. |
| seq | `tests/cplus_stl/run_seq.sh` | `CPLUS_STL_SEQ <cases> <pass> <fail>` | NOT_TESTED | Runner absent at base `a0b44b5e`; aggregate prints `NOT_TESTED seq: no sibling runner found`. |
| assoc | `tests/cplus_stl/run_assoc.sh` | `CPLUS_STL_ASSOC <cases> <pass> <fail>` | NOT_TESTED | Runner absent at base `a0b44b5e`; aggregate prints `NOT_TESTED assoc: no sibling runner found`. |
| views | `tests/cplus_stl/run_views.sh` | `CPLUS_STL_VIEWS <cases> <pass> <fail>` | NOT_TESTED | Runner absent at base `a0b44b5e`; aggregate prints `NOT_TESTED views: no sibling runner found`. |
| adaptors | `tests/cplus_stl/run_adaptors.sh` | `CPLUS_STL_ADAPTORS <cases> <pass> <fail>` | NOT_TESTED | Runner absent at base `a0b44b5e`; aggregate prints `NOT_TESTED adaptors: no sibling runner found`. |
| oldnew | `tests/cplus_stl/run_oldnew.sh` | `CPLUS_STL_OLDNEW <cases> <pass> <fail>` | NOT_TESTED | Runner absent at base `a0b44b5e`; aggregate prints `NOT_TESTED oldnew: no sibling runner found`. |
| cpp_compat | `tests/cplus_stl/run_cpp_compat.sh` | `CPLUS_STL_CPP_COMPAT <cases> <pass> <fail>` | NOT_TESTED | Runner absent at base `a0b44b5e`; aggregate prints `NOT_TESTED cpp_compat: no sibling runner found`. |
| abi_compat | `tests/cplus_stl/run_abi_compat.sh` | `CPLUS_STL_ABI_COMPAT <cases> <pass> <fail>` | NOT_TESTED | Runner absent at base `a0b44b5e`; aggregate prints `NOT_TESTED abi_compat: no sibling runner found`. |
| no_heap | `tests/cplus_stl/run_no_heap.sh` | `CPLUS_STL_NO_HEAP <cases> <pass> <fail>` | NOT_TESTED | Runner absent at base `a0b44b5e`; aggregate prints `NOT_TESTED no_heap: no sibling runner found`. |
| **aggregate** | `tests/cplus_stl/run_all.sh` | `CPLUS_STL_ALL <cases> <pass> <fail>` | FAIL (fail-closed) | 0 of 9 sibling runners found; `CPLUS_STL_ALL 0 0 0` with exit status 1. Zero gates is never a pass. |

A gate-specific marker is preferred, but the aggregate also accepts the last
captured `CPLUS_STL*` line ending in three non-negative integers. `CPLUS_STL_ALL`
lines emitted by a sibling are excluded from that fallback.

## How to refresh this table

Run the aggregate from the repository root with an explicit compiler:

```sh
CPLUS_BIN=/path/to/c+ sh tests/cplus_stl/run_all.sh
```

Optional settings: `CPLUS_STL_GATE_TIMEOUT` (default 600 s),
`CPLUS_STL_GATE_KILL_AFTER` (default 10 s), and `CPLUS_STL_ALL_OUT` (default
`build/cplus_stl_allgates`). Each gate runs from the repository root under
`timeout -k` with per-gate stdout/stderr captured to
`CPLUS_STL_ALL_OUT/<gate>.log`. Discovery also accepts
`tests/cplus_stl/<gate>/run.sh` and `tests/cplus_stl/<gate>/run_all.sh` as
fallback runner layouts.

Update a row only from that run's table: OK means a valid canonical record with
zero failures and exit status 0; FAIL means a failing or non-zero-exit gate;
MALFORMED, ZERO_CASES, NO_SUMMARY or TIMEOUT are failures; NOT_TESTED means no
runner was found or the runner itself reported NOT_TESTED. Missing, malformed
and timed-out gates always fail the aggregate, so a NOT_TESTED row must never
be recorded as a pass.

## Verification recorded for this document

Command:

```sh
cd /tmp/stl_allgates
CPLUS_BIN=/Users/haseeb-mir/Documents/Code/Cpp/c-plus-stdlib/build-alpha/c+ sh tests/cplus_stl/run_all.sh 2>&1
echo "EXIT=$?"
```

Exact output:

```text
cplus_stl_all: gates=9 timeout=600s kill-after=10s PATH=/usr/bin:/bin:/usr/sbin:/sbin:/opt/homebrew/bin:/usr/local/bin
gate           cases   pass  fail status      runner
policies           -      -     - NOT_TESTED  no runner
NOT_TESTED policies: no sibling runner found
seq                -      -     - NOT_TESTED  no runner
NOT_TESTED seq: no sibling runner found
assoc              -      -     - NOT_TESTED  no runner
NOT_TESTED assoc: no sibling runner found
views              -      -     - NOT_TESTED  no runner
NOT_TESTED views: no sibling runner found
adaptors           -      -     - NOT_TESTED  no runner
NOT_TESTED adaptors: no sibling runner found
oldnew             -      -     - NOT_TESTED  no runner
NOT_TESTED oldnew: no sibling runner found
cpp_compat         -      -     - NOT_TESTED  no runner
NOT_TESTED cpp_compat: no sibling runner found
abi_compat         -      -     - NOT_TESTED  no runner
NOT_TESTED abi_compat: no sibling runner found
no_heap            -      -     - NOT_TESTED  no runner
NOT_TESTED no_heap: no sibling runner found
cplus_stl_all: no sibling gates found; zero gates is never a pass
TOTAL              0      0     0 FAIL        0/9 found

CPLUS_STL_ALL 0 0 0
cplus_stl_all: found=0/9 not_tested=9 hard_fail=1 logs=/tmp/stl_allgates/build/cplus_stl_allgates/<gate>.log
EXIT=1
```

The `CPLUS_STL_ALL 0 0 0` line is deliberately zero: nothing was tested. The
non-zero exit is the fail-closed signal that the extension is **not** verified
in this worktree.
