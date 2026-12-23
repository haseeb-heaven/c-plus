# Section 14 has no executable conformance case for its negative claim

TGT-2 says the `c+` driver has no target of its own: a long-form `--target=`
reaches the C backend instead of switching C+ targets, so a wasm32-wasi request
fails for want of that target's sysroot. An absence cannot be expressed as a
passing or failing program, so it is recorded here with the command and its
output instead of being invented as a case.

```
$ build/c+ build --no-werror --target=wasm32-wasi \
    tests/spec_conformance/sections/s14-targets/pass/tgt_host_native.cp -o /tmp/x
In file included from .../runtime/cplus_runtime.c:15:
.../runtime/include/cplus/cplus.h:16:10: fatal error: 'stdio.h' file not found
```

The same command without `--target=` produces a native executable
(`s14-targets/pass/tgt_host_native.cp`). WebAssembly output for C+ programs is
produced by the website pipeline (`website/build.sh`, clang `--target=wasm32-wasi`
plus `wasm-ld`), documented in [docs/WEBASSEMBLY.md](../../../docs/WEBASSEMBLY.md);
it is not a `c+` target and this document makes no wasm safety claim (TGT-4).
