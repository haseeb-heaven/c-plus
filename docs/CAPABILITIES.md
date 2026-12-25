# Compiler and target capabilities

> **Experimental alpha — not production-ready.** This page states what the C+
> compiler 0.3.3-alpha claims and where the evidence lives. It makes no claim of
> full memory safety, POSIX compatibility or sandbox security beyond the tested
> behaviour.

## Targets

| Target | Selection | Output | Status | Notes |
| --- | --- | --- | --- | --- |
| `native` (default) | `--target=native` or host triple | host executable / object | supported | Host Clang/LLVM backend; see [LIMITATIONS](LIMITATIONS.md) §1 for platform evidence. |
| `wasm32-wasi` | `--target=wasm32-wasi` | WASI preview1 `.wasm` module | supported (local/CI tests) | Pinned `sysroot.tar` and wasm runtime objects shared with the browser playground. See [WEBASSEMBLY](WEBASSEMBLY.md) §6 and [LIMITATIONS](LIMITATIONS.md) §2a. |

`c+ --print-targets` lists the selectable targets and
`c+ --print-target-capabilities=<target>` (plus `--format=json`) reports the
capability matrix and whether the toolchain assets are present.
`wasm32-unknown-unknown`, `wasm64`, threads, SIMD and the component model are
**not** advertised or selectable.

## Safety analysis

| Capability | `native` | `wasm32-wasi` | Browser playground |
| --- | --- | --- | --- |
| C+ lowering (rewriter, RAII, defer, STL/template lowering) | yes | yes | yes |
| Static bounds / non-null / type checks | yes | yes | yes |
| Clang AST safety + ownership analysis | yes | yes | no (lowering only) |
| Dynamic bounds checks + checked arithmetic (runtime helpers) | yes | yes | yes |
| `--strict` fail-closed mode | yes | yes (no downgrade) | no (fixed Safe lowering) |
| Runtime sanitizers (`--sanitize=address|undefined|...`) | backend-dependent, compile-and-run probed | unsupported, rejected | unsupported |
| Threads | host-dependent | unsupported, compile-rejected | unsupported |
| `--auto-runtime` | yes | unsupported, rejected | unsupported |
| `c+ run` | yes | unsupported (use a WASI host) | n/a |

Runtime violation behaviour: on `native`, checks abort the process (sanitizer
message + `SIGABRT`). On `wasm32-wasi`, `__cplus_bounds_check` and the
checked-arithmetic helpers print the C+ diagnostic and trap the module; the
exit status comes from the WASI host. Neither is a proof of memory safety for
code outside the analysed/checked patterns.

## Toolchain metadata

`--print-target-capabilities=wasm32-wasi` reports the resolved backend, asset
directory and sysroot path. The pinned WASI artefact hashes are listed in
[WEBASSEMBLY](WEBASSEMBLY.md) §6.1 and in
`website/playground/cplus-wasm/build-manifest.json`. `c+ --print-sanitizers`
reports the host sanitizer backend and compile-and-run support boundary.

## Evidence

- `tests/wasm/run.sh` - shared native/WASM conformance cases (stdout, exit
  status, diagnostics), negative target/sanitizer/thread/STRICT checks,
  reproducible rebuilds and capability reporting. Cases report `PASS`, `FAIL`
  or `UNSUPPORTED`; unsupported cases are not counted as passes.
- `website/tests/compiler-wasm.test.mjs` and
  `website/playground/cplus-wasm/build.sh --check` - browser pipeline and
  bundle staleness.
- `tests/run_tests.sh`, `tests/core/run.sh` and
  `tests/spec_conformance/run_spec_conformance.sh` - native safety and language
  conformance.
