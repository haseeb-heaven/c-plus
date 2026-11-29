# C+ STL extension status

Status record for the C+ STL extension gates. PASS results below are from fresh
commands in this worktree on 2026-11-29. The top-level evidence row records the
pre-integration run and its clean-base A/B. A gate is PASS only when its
canonical record reports zero failures and the command exits successfully.

Scope: `/Users/haseeb-mir/Documents/Code/Cpp/c-plus-stdlib`, integration branch
`feature/stl-template-alpha`, base `origin/alpha-version` at
`2d4e08d51249cf8f7cf2243820e7669a1b9704d9`. The STL implementation is committed
in 30 atomic commits; this record does not claim a merge or push.

## Gate status table

| Gate | Command | Status | Evidence |
| --- | --- | --- | --- |
| policies | `tests/cplus_stl/run_policies.sh` via aggregate | PASS | `CPLUS_STL_POLICIES 5 5 0` |
| templates | `tests/cplus_stl/run_templates.sh` via aggregate | PASS | `CPLUS_STL_TEMPLATES 12 12 0` |
| seq | `tests/cplus_stl/run_seq.sh` via aggregate | PASS | `CPLUS_STL_SEQ 7 7 0` |
| assoc | `tests/cplus_stl/run_assoc.sh` via aggregate | PASS | `CPLUS_STL_ASSOC 12 12 0` |
| views | `tests/cplus_stl/run_views.sh` via aggregate | PASS | `CPLUS_STL_VIEWS 16 16 0` |
| adaptors | `tests/cplus_stl/run_adaptors.sh` via aggregate | PASS | `CPLUS_STL_ADAPTORS 4 4 0` |
| oldnew | `tests/cplus_stl/run_oldnew.sh` via aggregate | PASS | `CPLUS_STL_OLDNEW 15 15 0` |
| cpp_compat | `tests/cplus_stl/run_cpp_compat.sh` via aggregate | PASS | `CPLUS_STL_CPP 57 57 0` |
| abi_compat | `tests/cplus_stl/run_abi_compat.sh` via aggregate | PASS | `CPLUS_STL_ABI 31 31 0` |
| no_heap | `tests/cplus_stl/run_no_heap.sh` via aggregate | PASS | `CPLUS_STL_NOHEAP 55 55 0` |
| **aggregate** | `CPLUS_BIN="$PWD/build/c+" CPLUS_STL_ALL_OUT="$PWD/build/cplus_stl_allgates" sh tests/cplus_stl/run_all.sh` | **PASS** | `CPLUS_STL_ALL 214 214 0`; 10/10 runners found |
| top-level evidence (pre-integration) | `sh tests/run_all_evidence.sh` | FAIL — STL row PASS | `evidence aggregate: 26 passed, 8 failed`; `ok cplus-stl`; 10/10 STL runners found |
| native CTL | `sh tests/ctl/run_ctl_tests.sh` | PASS | `ctl tests: 13 passed, 0 failed` |
| core regression | `sh tests/run_tests.sh` | PASS | `C+ tests: 196 passed, 0 failed, 0 documented gaps (NOT passes)` |
| STL no-heap audit | `sh tests/cplus_stl/run_no_heap_audit.sh` | PASS | `CPLUS_STL_NOHEAP_AUDIT 24 0 PASS` |
| shared-primitive no-heap audit | `sh tests/cplus_stl/run_no_heap_root.sh` | PASS | `NO_HEAP_ROOT 2 0 PASS` |
| whitespace | `git diff --check` | PASS | Exit status 0; no output |

## Example and E2E refresh

The 15 documented old/new examples now execute literal `std::` templates with
concrete element types and explicit policies. Their gate no longer links legacy
shim objects or uses `--no-werror`; it runs every example twice, requires empty
stderr and byte-exact deterministic output, and rejects heap-allocator symbol
references. The C++ compatibility gate compiles the same examples with the
vendored CTL include path. The top-level evidence runner now invokes the full
STL aggregate.

The migration exposed and fixed two emitted API omissions: `std::string::compare`
and `std::stack::top`. The canonical template examples exercise both methods.
Legacy `seq_*`, `assoc_*`, and `adaptor_*` examples remain separate compatibility
coverage rather than being replaced or deleted.

## Top-level evidence and clean-base A/B

The pre-integration standard evidence entry point completed with 26 passing and
8 failing suites. Its `cplus-stl` row passed with all 10 STL runners found and no hard
failures. The failing suites were corpora (18/2), scenarios (50/2), hundred
suites (28/2), deep stdlib (72/84), contract validation, issue 214, issue 215,
and issues 217–219 (0/3).

A separate compiler built from an untouched `git archive HEAD` at
`c48baf37f33675c21d16c3c6f321eee2a4470f0e` reproduced all eight failures with
identical counts. The failures are existing positional-format handling,
`print()` newline expectations, strict non-null diagnostics, and lifetime-bounds
behavior; none is an STL gate failure. No failing assertion or warning was
disabled, and the unrelated Goose sample gate was not added to this runner.

## Stable-growth evidence

Typed vectors use chained segments; strings use stable top-block growth;
node-based CTL families allocate nodes separately. The C+ flat set/map and
multiset/multimap spellings now use CTL trees, SwissMap and HashMap use CTL
unordered trees, and BitVector stores booleans in CTL list nodes. Native CTL
regressions cover duplicate-tree address stability, unordered-map growth
stability, and list-node stability through repeated growth and insertion.

Fixed arrays and bounded in-place vectors do not grow beyond their declared
capacity. `Span` and `StringView` are borrowed pointer/length views and do not
allocate or accept memory policies.

## Build and refresh

The compiler was rebuilt before the aggregate and core runs:

```sh
cmake --build build -j4
```

Refresh the aggregate with an explicit compiler and a log directory whose
parent already exists:

```sh
CPLUS_BIN="$PWD/build-alpha/c+" \
CPLUS_STL_ALL_OUT="$PWD/build/cplus_stl_allgates" \
sh tests/cplus_stl/run_all.sh
```

The aggregate fails closed for missing, malformed, zero-case, timed-out, or
non-zero-exit gates. These results are host- and toolchain-specific execution
evidence, not a proof of memory safety or cross-platform validation.
