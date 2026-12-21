# C+ browser compiler (WebAssembly) feasibility report

Date: 2026-12-22
Branch: `feature/wasm-compiler` (based on `website`)
Status: **blocked** — the full C+ compiler cannot link or run in the browser yet.
Playground WASM mode stays **disabled**. No mock compiler was added.

## Goal

Compile and execute real C+ source in the GitHub Pages playground with no
backend, using the real C+ compiler and its safety checks.

## What was tested

Tooling used for the attempt:

- Emscripten `7.0.5-git` (Homebrew, macOS arm64)
- Host Clang/LLVM `23.1.7` from Homebrew
- CMake + Ninja
- Node.js for running Emscripten output

### 1. Default Emscripten CMake configure

Command:

```sh
emcmake cmake -S . -B scratch/wasm-cmake -G Ninja
```

Result: **failed** at `CMakeLists.txt:35`.

```
Could not find a package configuration file provided by "LLVM"
```

### 2. Emscripten CMake configure with host LLVM/Clang paths

Command:

```sh
emcmake cmake -S . -B scratch/wasm-cmake -G Ninja \
  -DLLVM_DIR=/opt/homebrew/opt/llvm/lib/cmake/llvm \
  -DClang_DIR=/opt/homebrew/opt/llvm/lib/cmake/clang
```

Result: **configure succeeded**, but it selected the host LLVM/Clang package,
host `llvm-config`, and host `/usr/bin/clang` as the backend.

### 3. Full `c+` build to WebAssembly

Command:

```sh
cmake --build scratch/wasm-cmake --target c+ -- -j4
```

Result: **17 of 18 build steps succeeded, then link failed**.

- All C+ compiler sources compiled to WebAssembly objects with `em++`.
- `runtime/cplus_runtime.c` compiled and archived as a 172 KB wasm static
  library (`libcplus_runtime.a`).
- The final link tried to link host arm64 Mach-O Clang archives (for example
  `libclangBasic.a`), the host `libLLVM.23.1.dylib`, host `libz3.dylib`,
  `-lz`, `-lzstd`, `-lxml2`, `-lxcselect`, and the macOS `-framework CoreServices`.

First link error:

```
em++: error: CoreServices: No such file or directory
```

Host LLVM libraries are Darwin arm64 binaries, not wasm objects. The wasm
linker cannot consume them. Homebrew LLVM libs total about 1.3 GB on this host.

### 4. LLVM-free lowering frontend probe

The lowering passes have no LLVM/Clang includes:

- `compiler/Sema/CPlusLexer.cpp`
- `compiler/Sema/CPlusRewriter.cpp`
- `compiler/Sema/SemaCPlus.cpp`
- `compiler/Sema/StlTemplateLowering.cpp`
- `compiler/Sema/RaiiLowering.cpp`
- `compiler/Sema/StaticBoundsCheck.cpp`
- `compiler/Sema/NonNullCheck.cpp`
- `compiler/Diagnostics.cpp`
- `compiler/Analysis/BoundsAnalysis.cpp`

Each compiled to a wasm object with `em++ -std=c++20 -fno-rtti`.

A probe called `rewriteCPlusSource`, `checkStaticBounds`,
`checkNonNullAssignments`, `lowerRaii`, and `lowerExceptions` on a Hello World
source. It linked and ran in Node:

```
errors=0 warnings=0
--- lowered C ---
#line 1 "main.cp"
#include <stdio.h>

int main(void) {
    printf("Hello from C+\n");
    return 0;
}
```

Probe sizes: 1.4 MB `.wasm` + 128 KB `.js`. The probe is a feasibility check
only. It skips the Clang AST/Ownership safety checks, so it is **not** a
complete C+ compiler and is not connected to the playground.

## Component compatibility

| Component | Files | Depends on LLVM/Clang | Compiles to wasm object |
|---|---|---|---|
| Lexer and C+ syntax lowering | `CPlusLexer`, `CPlusRewriter`, `SemaCPlus`, `StlTemplateLowering` | No | Yes |
| RAII and exception lowering | `RaiiLowering`, `CPlusRewriter::lowerExceptions` | No | Yes |
| Static non-null / bounds checks | `NonNullCheck`, `StaticBoundsCheck`, `BoundsAnalysis` | No | Yes |
| Diagnostics | `Diagnostics.cpp` | No | Yes |
| Type checker | `Sema/TypeChecker.*` | Yes — Clang AST | Header compile yes; link needs wasm Clang |
| AST safety checks | `Sema/AstSafetyCheck.cpp` | Yes — Clang AST + Tooling | Header compile yes; link needs wasm Clang |
| Ownership analysis | `Analysis/OwnershipAnalysis.*` | Yes — Clang AST + Tooling | Header compile yes; link needs wasm Clang |
| Driver / CLI | `Main.cpp`, `Driver/Driver.cpp`, `TempSupport.h` | Yes — LLVM Program/raw_ostream/FileSystem | Header compile yes; link needs wasm LLVM |
| Source manager | `SourceManager.cpp` | Yes — Clang FileManager, LLVM MemoryBuffer | Header compile yes; link needs wasm Clang/LLVM |
| C+ runtime | `runtime/cplus_runtime.c` | No | Yes (static archive) |

## Concrete blockers

1. **No WebAssembly LLVM/Clang libraries exist in this repo or on this host.**
   The C+ compiler links static Clang component archives and LLVM support
   libraries. The build has no WebAssembly versions of those libraries.

2. **The driver spawns a host process.** `findClangBinary()` prefers
   `/usr/bin/clang` (`compiler/Driver/Driver.cpp:340-371`), and the driver calls
   host Clang through `llvm::sys::ExecuteAndWait`
   (`compiler/Driver/Driver.cpp:142`, `:1461`, `:1484`). Browsers cannot spawn
   processes or access the host filesystem.

3. **Safe mode requires in-process Clang AST analysis.**
   `checkAstSafety()` uses `clang::tooling::buildASTFromCodeWithArgs`
   (`compiler/Sema/AstSafetyCheck.cpp:9724`). `TypeChecker` and
   `OwnershipAnalysis` also operate on Clang AST nodes. Dropping them would
   disable C+ safety checks, which is not allowed.

4. **Runtime threading APIs are host-oriented.** `runtime/cplus_runtime.c`
   uses `pthread`, `pthread_atfork`, `unistd`, `__thread`, and
   `setjmp`/`longjmp`. Emscripten can compile it, but full thread/atfork
   behavior needs browser worker/shared-memory work. GitHub Pages cannot set
   COOP/COEP headers, so a single-thread build is the safer target.

5. **Filesystem assumptions.** The driver writes temporary lowered `.c` files,
   lowers `.hp` headers beside includes, locates the runtime archive and SDK
   headers from the executable directory, and runs clang on files. A browser
   build needs an embedded virtual filesystem (MEMFS) containing SDK headers,
   runtime source/archive, and sysroot headers.

6. **Execution step is unbuilt.** Even after compiling to wasm, the playground
   still needs a browser runner that instantiates the produced wasm module,
   routes stdout/stderr, returns the exit code, and enforces time/memory limits.

## Smallest viable architecture (no fake compiler)

1. **C+ frontend wasm** — build the real LLVM-free lowering passes (proven
   above) plus embedded SDK `.hp` headers into a wasm module. It takes C+
   source and returns lowered C and lowering diagnostics.

2. **WASM Clang/LLVM build** — build LLVM + Clang with Emscripten for the
   WebAssembly target, like the Safe-C project does (`playground/build.sh`,
   `build-playground.yml`, release-hosted `clang.wasm.gz` around 107 MB). This
   is the missing blocker. It must expose Clang's AST/Tooling libraries so the
   C+ type checker, AST safety checks, and ownership analysis stay enabled.

3. **C+ driver wasm** — cross-compile the real `c+` driver against the wasm
   LLVM/Clang libraries. Replace subprocess spawning with an in-process Clang
   invocation or a worker message bridge, and replace host paths with MEMFS.
   Compile lowered C with the wasm Clang, link `libcplus_runtime.a` and libc,
   and emit a runnable `.wasm`.

4. **Browser runner + adapter** — run compile and execute inside Web Workers,
   return diagnostics/stdout/stderr/exit code, enforce time and memory limits.
   Connect only after end-to-end tests pass.

This is a compiler port plus a large LLVM/Clang Emscripten build, not a web
UI change. Until it exists, `website/playground/wasm-config.js` stays
`enabled: false` and the playground clearly reports preview mode.

## Not verified yet

- No real C+ wasm compiler artifact was produced.
- Phase 2-4 items (Hello World compile/run, C compatibility, RAII, bounds
  failure, syntax/type errors, multiple runs, time/memory limits, native/WASM
  parity) are not run because the compiler link is blocked.
- Native compiler sources and behaviour were not modified.
