# Issue #252 — C/C++/C+ interoperability regression lab

Additive regression coverage for the C ABI preservation contract. Four real
translation units are compiled by three different compilers and linked into a
single executable; no source inspection, no skips, no `|| true` masking and no
warning suppression.

Runner: `sh tests/abi/issue252_interop/run.sh`. `CPLUS_BIN` overrides the
`c+` driver path (default `build/c+`).
Final result: **`issue252_interop: 39 passed, 0 failed`** (runner exit code
**0**). Gates: `tests/compiler/abi_gate/run.sh` now runs this lab and a
transcript checker (`12 suites`, all passing).

## 1. Files

| file | role |
| --- | --- |
| `issue252_interop_shared.h` | plain-C ABI contract shared by all three compilers (no C+/C++-only types) |
| `issue252_interop_c.c` | C TU (`/usr/bin/clang`): struct layout, sum, by-value bump, call-chain entry |
| `issue252_interop_cpp.cpp` | C++ TU (`/usr/bin/clang++`): real class + out-of-line mangled helper, `extern "C"` exports |
| `issue252_interop_cplus.cp` | C+ TU (`./build/c+ --strict`): safe `__builtin_memcpy` boundary, layout, by-value bump |
| `issue252_interop_driver.c` | plain C driver: computes every expected layout from `sizeof`/`_Alignof`/`offsetof` |
| `expected_symbols_{c,cpp,cplus}.txt` | exact `nm -gU` names required from each object |
| `cases/neg_pointer_subscript.cp` | must be REJECTED: unverifiable-extent pointer subscript |
| `cases/neg_format_string.cp` | must be REJECTED: non-literal `printf` format |
| `cases/pos_safe_boundary.cp` | must be ACCEPTED: `__builtin_memcpy` walk + literal format |
| `run.sh` | restricted-PATH, bounded-timeout, exit-code-accounting runner |
| `artifacts/results.log` | machine-readable commands, exit codes, PASS/FAIL records, diagnostics |
| `artifacts/driver.stdout`, `driver.stderr` | driver output (15 checks; stderr 0 bytes) |
| `artifacts/nm_i252_{c,cpp,cp}.txt` | exported symbols of each object |
| `artifacts/i252_{c,cpp,cp,driver}.o`, `i252_app` | generated objects / linked executable |

## 2. Environment (captured in `artifacts/results.log`)

| item | value |
| --- | --- |
| date (UTC) | `2026-11-29T04:40:02Z` (latest green run) |
| arch / os | `arm64` / `Darwin` |
| C / C++ compiler | `/usr/bin/clang`, `/usr/bin/clang++` — Apple clang 16.0.0 (clang-1600.0.26.6) |
| C+ driver | `build/c+` — `C+ 0.1.0`, `--strict --sanitize=none` |
| symbol tool | `/usr/bin/nm` |
| PATH | `/usr/bin:/bin`, `CPLUS_CLANG=/usr/bin/clang` |
| timeouts | compile 120–180 s, link 180 s, run/nm/check 60 s |
| prerequisite | `build/libcplus_runtime.a` (repo-built, not rebuilt here) |

## 3. Exact commands and exit codes

Reproduced from `results.log`; `$ROOT` = repository root, `$L` =
`tests/abi/issue252_interop`, `$O` = `$L/artifacts`. **Every build/link/run
command below exited 0.**

```sh
/usr/bin/clang -std=c11 -Wall -Wextra -pedantic -I$ROOT/$L \
  -c $L/issue252_interop_c.c -o $O/i252_c.o
/usr/bin/clang++ -std=c++17 -Wall -Wextra -pedantic -x c++ -I$ROOT/$L \
  -c $L/issue252_interop_cpp.cpp -o $O/i252_cpp.o
$ROOT/build/c+ --strict --sanitize=none $L/issue252_interop_cplus.cp \
  -c -o $O/i252_cp.o -- -I$ROOT/$L
/usr/bin/clang -std=c11 -Wall -Wextra -pedantic -I$ROOT/$L \
  -c $L/issue252_interop_driver.c -o $O/i252_driver.o
/usr/bin/clang++ $O/i252_driver.o $O/i252_c.o $O/i252_cpp.o $O/i252_cp.o \
  $ROOT/build/libcplus_runtime.a -lm -pthread -o $O/i252_app
$O/i252_app                                      # 15/15 checks match, stderr empty
/usr/bin/nm -gU $O/i252_c.o $O/i252_cpp.o $O/i252_cp.o
```

FFI boundary probes (negative cases must fail; positive must pass):

```sh
$ROOT/build/c+ -fsyntax-only --strict --sanitize=none $L/cases/neg_pointer_subscript.cp   # rc=1
$ROOT/build/c+ -fsyntax-only --strict --sanitize=none $L/cases/neg_format_string.cp       # rc=1
$ROOT/build/c+ -fsyntax-only --strict --sanitize=none $L/cases/pos_safe_boundary.cp       # rc=0
```

## 4. Results by property

Transcript sections and PASS counts (`artifacts/results.log`):
`build_and_run=7`, `layout_parity=9`, `mixed_tu=3`,
`symbol_preservation=17`, `ffi_rejection=3` — **39 total, 0 FAIL records**.

### C struct layout / calling-convention parity (9 runner checks + driver)
The driver derives expected values locally from `sizeof(i252_record)`,
`_Alignof` and `offsetof` for all eight fields plus `sizeof(void *)`.
All three TUs report the same layout (host `48/8`, offsets `0,4,8,16,24,32,40`,
pointer `8`). Records passed **by value** through the C and C+ entry points
produce byte-identical results and leave the caller struct unchanged.

### Mixed C / C++/C+ translation units (7 build/link/run + 3 runner checks)
One executable contains a clang C object, a genuine clang++ C++ object
(mangled `__Z20i252_cpp_impl_helperi`) and a STRICT c+ object. The chain
`C driver -> C chain -> C++ transform -> C+ add/sum -> C sum` returns the
expected `33` for seed `7`, and the C layout view filled through the chain
still matches the host. Driver stderr is 0 bytes.

### Exported symbol preservation (17 checks)
Exact `nm -gU` names (all `T _<name>`, Mach-O leading underscore):

| object | plain-C exports |
| --- | --- |
| C | `i252_c_sum`, `i252_c_layout`, `i252_c_bump`, `i252_c_chain` |
| C++ | `i252_cpp_layout`, `i252_cpp_transform` (plus one intentional mangled C++ helper) |
| C+ | `i252_cp_add`, `i252_cp_sum_safe`, `i252_cp_layout`, `i252_cp_bump` |

No ` T __Z` in the C or C+ objects; no mangled export of
`i252_cpp_layout`/`i252_cpp_transform` in the C++ object.

### Safe FFI boundary rejection (3 checks)
Both negative cases exited **1** with the exact diagnostics:

```
error: [CPLUS-FFI] pointer parameter 'p' has unverifiable extent; subscript cannot be proven safe
error: [CPLUS-FFI] format string is not a string literal (potentially insecure)
```

The safe counterpart (`__builtin_memcpy` on a walking pointer, literal format)
exited **0**. No diagnostic was suppressed and no case was skipped.

## 5. Scope / what this does not claim

Evidence is for the host toolchain above (arm64-apple-darwin, Apple clang 16)
and the supported `build/c+` driver. It adds **tests only**: no compiler,
runtime, libc, stdlib header, C ABI layout or existing test was changed. It does
not claim Windows x86/MSVC/UCRT layout, C++ name-mangled *ABI* interchange,
type-safe variadics or safety of arbitrary raw pointers. CTest registration is
owned by the parent session (outside this suite's scope); the lab is wired into
`tests/compiler/abi_gate/run.sh`, which this repository runs as its ABI gate.
