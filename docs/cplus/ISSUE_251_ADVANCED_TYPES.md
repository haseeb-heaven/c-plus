# Issue #251 - Advanced Types and Language Features Expansion

Branch: `feature/issue-251-advanced-types` (created from `74eca040`).
Scope: the largest subset that works with the current C+ compiler without
inventing a new language syntax or changing any existing C/C++ ABI.

## Delivered (verified)

| Issue area | C+ implementation | Evidence |
| --- | --- | --- |
| Fixed-width integers | `int8..uint64` typedefs in `stdlib/advanced_types.hp`; `int128/uint128` via compiler 128-bit type when available | `sizeof(int8)=1`, `sizeof(int64)=8`, `sizeof(intptr)=8` printed by the demo |
| Arbitrary widths | `int7`, `uint13`, `int24`, `int33`, `uint55` bit-field values with `*_get`/`*_set` accessors; packed wire variants `int24_packed`, `uint55_packed` | `WIDTHS -5 4095` in the golden output |
| Defined overflow semantics | `int32_add_checked`, `int32_mul_checked`, `uint32_add_checked`, `int64_add_checked` using compiler overflow builtins | `CHECKED 0 0` - both overflowing cases refused, no UB |
| Endian/pointer-sized types | `uint16_le/be`, `uint32_le/be`, `intptr`, `uintptr`, byte-order helpers | `ENDIAN ... 4660 13330 1` |
| UUID and low-level aliases | `Uuid`, `uuid_zero`, `uuid_equal`, `Byte`, `Word16/32/64` | `uuid_equal` returns 1 |
| Math vectors | `Vec2f`, `Vec4f` added alongside existing `Vec2d`/`Vec3d`; dot, add, scale, length, normalize | `MATH 5 0.333333 -1` |
| Geometry | `Point2`, `Point3`, `Rect`, `AABB`, `Sphere`, `Ray`, `Plane`, `Quaternion`, `Complex`, `Fixed` | `GEOM 1 1 ...` |
| Colors | `RGB8`, `RGBA8`, `ColorF`, `ColorHSV`, `ColorHSL` | `RGB8::luminance` and `ColorF::to_linear` in the demo |
| Safety wrappers | `result_int`, `result_string_value`, `variant_int_string`, `soa_int`; `Optional`, `Span` and `StringView` already shipped | `SAFE 1 42 cplus 2 1 7` |
| No heap | All types are inline values; gate greps the three new headers for allocator call sites | `CPLUS_ADVANCED_TYPES 2 2 0` |

## NOT_IMPLEMENTED (honest limits of the current compiler)

- Real `Optional<T>`, `Result<T,E>`, `Variant<T...>`, `Simd<T,N>`, `BitSet<N>`, `Vec<T,N>` templates - no template parser.
- `int256/int512` arithmetic and arbitrary widths above 64 bits - no multi-limb arithmetic in this subset.
- Swizzling (`color.rgba`, `vector.xyz`) - no property/overload support.
- Compile-time reflection, constexpr execution, generic type generation, field introspection, layout inspection - needs a Clang Sema/AST frontend change.
- `defer`, contracts, structured bindings, multiple return values, distinct types - new language syntax, explicitly out of scope.
- SIMD intrinsics and architecture-specific optimizations - backend work, not yet wired.
- Atomic wrappers and units/dimensional types with compile-time unit checking - planned, not shipped here.

## Compatibility and memory

No existing C struct, C ABI, exported symbol, `sizeof`/`alignof`, or C++ standard-library
semantics was changed. All new types live in new `.hp` headers. Nothing allocates:
the headers contain no `malloc`, `calloc`, `realloc`, `free` or `cplus_alloc` call sites.
Borrowed views remain non-owning.

## Verification

    ./build/c+ -I. examples/cplus_samples/35_advanced_types.cp -o /tmp/adv_demo
    CPLUS_BIN=$PWD/build-alpha/c+ sh tests/cplus_advanced/run.sh
    # CPLUS_ADVANCED_TYPES 2 2 0

    CPLUS_BIN=$PWD/build-alpha/c+ sh tests/run_tests.sh
    # C+ tests: 196 passed, 0 failed
