# CMake consumer example

A minimal project that consumes an installed C+ SDK and compiles a C+ source
through it. Nothing here knows where the SDK lives; `find_package(cplus CONFIG)`
does.

```sh
cmake -S . -B build -DCMAKE_PREFIX_PATH=/opt/cplus
cmake --build build
./build/bin/hello
```

`-DCPLUS_ROOT=/opt/cplus` works instead of `CMAKE_PREFIX_PATH`. The SDK must be
installed first — either an extracted release tarball or
`cmake --install <build> --prefix /opt/cplus` from the C+ source tree. See
[docs/INTEGRATING.md](../../../docs/INTEGRATING.md) for the full install →
configure → build sequence.

`src/hello.cp` uses a class with `drop()` cleanup, a `managed` allocation and a
plain C struct, so a successful run shows all three working:
`Point: sizeof=8 (3, 4)`, `hello cmake`, `box=42`, `bye cmake`.
