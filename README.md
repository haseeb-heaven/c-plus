<!-- C+ project README -->
<h1 align="center">C+</h1>

<p align="center">
  <img src="https://d2ol7oe51mr4n9.cloudfront.net/user_3JErG8zqlGYsweMFsNFFIyLXBPW/d8b86101-36f0-420a-b06f-9f6427f3c909.png" alt="C+ — The safest next version C++ never shipped" width="680">
</p>

<p align="center">
  <a href="https://github.com/haseeb-heaven/c-plus/stargazers"><img src="https://img.shields.io/github/stars/haseeb-heaven/c-plus?style=flat-square" alt="GitHub stars"></a>
  <a href="LICENSE"><img src="https://img.shields.io/badge/license-MIT-blue?style=flat-square" alt="License: MIT"></a>
  <a href="https://isocpp.org/"><img src="https://img.shields.io/badge/C%2B%2B-17-blue?style=flat-square" alt="C++17"></a>
</p>

## ✨ What is C+?

C+ is a new programming language designed by Me — a C extension language in the family of C3, Odin, and Zig, built around stronger compile-time and runtime safety.

In plain terms: if you know C, you already know how most C+ code reads. You write `.cp` source files with familiar C syntax, pointers, structs, and direct control over memory layout, and the `cplus` compiler builds native programs that keep the C ABI and can call existing C libraries. The difference is that C+ asks you to state who owns a resource, who is only borrowing it, and when cleanup happens — so many common C mistakes are caught before the program runs, and checked operations stop with a clear error instead of silently corrupting memory.

You do not have to rewrite a C codebase to start. Existing C code can come in through legacy mode, and you can then move files to strict mode one at a time, adding ownership, checked containers, and deterministic cleanup where they matter most.

Current release: [**v0.3.2-alpha**](https://github.com/haseeb-heaven/c-plus/releases/tag/v0.3.2-alpha) · [VS Code SDK](https://github.com/haseeb-heaven/c-plus/releases/tag/vscode-sdk-v0.1.0) · [CHANGELOG.md](CHANGELOG.md)

## 🚀 What C+ does

C+ keeps the parts of C that systems programmers rely on — small language, predictable layout, no hidden runtime, direct hardware and library access — and adds the safety and ergonomics modern C-like languages are expected to have:

- **Familiar C, safer defaults** — C syntax and semantics, `.cp` files, C ABI compatibility, and direct calls into C libraries.
- **Two modes** — *legacy mode* accepts existing C-style code for gradual migration; *strict mode* (`--strict`) turns on the full set of ownership, borrowing, and cleanup checks.
- **Ownership and deterministic cleanup** — `own` / `borrow` annotations, move semantics, RAII-style scope cleanup, and `defer`, so resources are released exactly once, in a predictable order.
- **Checked standard library** — bounds-checked `String`, `Array`, and `Map` containers, plus optional zero-heap `stdlibs` you include only when you want them.
- **Safe-C library** — `_s`-suffixed checked functions (for example `alloc_s`, `strcpy_s`, `memcpy_s`) with explicit capacities and status returns, in the spirit of C11 Annex K.
- **No-heap memory options** — a datastack and arena allocators for code that must avoid heap allocation entirely.
- **C interop tooling** — an FFI for calling C from C+ and a header transpiler for bringing C declarations across.
- **Cross-platform** — Windows, Linux, and macOS, with a VS Code extension for editing support.

## 🛡️ Safety

C+ safety comes in two layers. First, the compiler proves as much as it can before your program ever runs. Second, the operations that can only be judged while the program is running are checked at that moment and fail cleanly.

### Compile-time safety

In strict mode, the compiler rejects whole classes of bugs before there is a binary to run:

| Check | What it prevents |
| --- | --- |
| Ownership and borrowing | Use-after-free, double-free, and dangling borrows |
| Move semantics | Using a value after ownership has moved |
| RAII and `defer` cleanup | Leaked files, memory, and handles on early returns |
| Nullability and definite assignment | Dereferencing pointers that may be null, reading uninitialized variables |
| Type and signature checking | Mismatched arguments, implicit conversions that lose data |
| Checked containers by construction | Hand-rolled length bookkeeping that drifts from the buffer |

### Runtime safety

What cannot be proven ahead of time is checked while the program runs, with a clear trap message instead of undefined behavior:

- **Bounds checks** on checked `String`, `Array`, and `Map` access.
- **Overflow checks** on checked arithmetic, so integer wraparound is reported rather than silent.
- **Null and capacity checks** in Safe-C `_s` functions, which return a status you must handle.
- **Allocation checks** — failed or oversized allocations are reported, never handed back as a usable pointer.
- **Datastack and arena guards** — exhaustion of a fixed region is a clean error, not a heap smash.

Safety has honest limits. Legacy mode, raw pointers, and FFI calls into C are not magically made safe — they keep C semantics so existing code keeps working, and the checks apply where you opt into strict mode and the checked libraries. C+ is also not a complete ISO C replacement. See [Limitations](docs/LIMITATIONS.md) for the full list.

## 📚 Examples

Build the compiler and run a verified example from this repository:

```bash
git clone -b alpha-version https://github.com/haseeb-heaven/c-plus.git
cd c-plus
cmake -S . -B build && cmake --build build
./build/cplus run examples/stdlibs/example_002_arrays.cp
./build/cplus --strict run examples/safelibs/example_001_alloc_s.cp
```

Every path below exists in this repository on the `alpha-version` branch:

| Example | What it shows |
| --- | --- |
| [examples/README.md](examples/README.md) | Index of all examples |
| [examples/stdlibs/example_002_arrays.cp](examples/stdlibs/example_002_arrays.cp) | Bounds-checked arrays from the standard library |
| [examples/safelibs/example_001_alloc_s.cp](examples/safelibs/example_001_alloc_s.cp) | Checked allocation with Safe-C `alloc_s` |
| [examples/stdlib_migration/modern_string.cp](examples/stdlib_migration/modern_string.cp) | Migrating C string code to checked `String` |
| [examples/apps/README.md](examples/apps/README.md) | Proof-backed sample applications |
| [examples/games/README.md](examples/games/README.md) | Sample games |

### Documentation and project links

- [Documentation](docs/README.md)
- [FFI guide](docs/FFI.md)
- [Limitations](docs/LIMITATIONS.md)
- [CHANGELOG.md](CHANGELOG.md)
- [Contributing](CONTRIBUTING.md)
- [License](LICENSE)

## 🎨 Nuklear and microui

C+ programs can build immediate-mode graphical interfaces with the vendored [Nuklear](https://github.com/Immediate-Mode-UI/Nuklear) and [microui](https://github.com/rxi/microui) libraries, driven through SDL2 backends and the C+ FFI. There is no separate C+ wrapper to learn — you call the same C API the upstream projects document, from C+ code.

<p align="center">
  <a href="https://github.com/Immediate-Mode-UI/Nuklear"><img src="https://github.com/haseeb-heaven/c-plus/raw/alpha-version/assets/nuklear_gui.png" alt="Nuklear GUI" width="420"></a>
  <a href="https://github.com/rxi/microui"><img src="https://github.com/haseeb-heaven/c-plus/raw/alpha-version/assets/microui_gui.png" alt="microui GUI" width="420"></a>
</p>

See the [FFI guide](docs/FFI.md) for calling these libraries from C+, and [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) for the upstream licenses. SDL is available from [libsdl-org/SDL](https://github.com/libsdl-org/SDL).
