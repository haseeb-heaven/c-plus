# Section 14 target policy after issue #438

TGT-1 and TGT-2 are now enforced by executable checks:

```
$ build/c+ --print-targets
native      <host-triple>      host C and C+ executable (default)
wasm32-wasi wasm32-wasi    WASI preview1 WebAssembly module

$ build/c+ --print-target-capabilities=wasm32-wasi
target: wasm32-wasi
...
```

`--target=wasm32-wasi` builds a pinned WASI preview1 module; `s14-targets/pass/
tgt_host_native.cp` remains the native conformance case. The previous absence
recorded here (a long-form `--target=` passing through to the backend and
failing for lack of a sysroot) no longer holds: unknown target names are now
rejected by the driver with `unsupported target`.

The CLI target's conformance, negative configuration, STRICT-rejection parity
and reproducible-build checks live in `tests/wasm/run.sh`, with the target
contract documented in [docs/WEBASSEMBLY.md](../../../docs/WEBASSEMBLY.md) §6
and [docs/LIMITATIONS.md](../../../docs/LIMITATIONS.md) §2a. No WASM case is
added under `pass/` because this runner executes the produced artifact
natively, which a `.wasm` module is not.
