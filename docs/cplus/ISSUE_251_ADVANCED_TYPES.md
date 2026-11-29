# Issue #251 - Advanced Types and Language Features Expansion

Branch: `feature/issue-251-advanced-types` (created from `74eca040`), merged
into `alpha-version` via #254. The literal STL follow-up is on
`feature/stl-template-alpha`.
Scope: the largest subset that works with the current C+ compiler without
inventing a new language syntax or changing any existing C/C++ ABI.

## Delivered (all gates verified)

| Issue area | C+ implementation | Gate |
| --- | --- | --- |
| Fixed-width integers | `int8..uint64`, `int128/uint128`, `intptr/uintptr` in `stdlib/advanced_types.hp` | `CPLUS_ADVANCED_TYPES 2 2 0` |
| Arbitrary widths / packing | `int7`, `uint13`, `int24`, `int33`, `uint55` bit-field values; packed variants | above |
| Defined overflow | `int32_add_checked`, `int32_mul_checked`, `uint32_add_checked`, `int64_add_checked` | above |
| Endian / UUID / low-level | `uint16_le/be`, `uint32_le/be`, byte swaps, `Uuid`, `Byte`, `Word16/32/64` | above |
| 256-bit integers | `int256`, `uint256` with 4 inline limbs, add/sub/compare/bit-length/decimal | `WIDEINT 3 3 0` |
| Portable SIMD-like values | `Simd4i`, `Simd4f` with inline lanes, add/sub/mul/select/reduce | `SIMD 2 2 0` |
| Bit types | `BitSet64`, `BitSet128` with set/clear/test/toggle/count/any/all/none | `BITSET 3 3 0` |
| Safety wrappers | `result_int`, `result_string_value`, `variant_int_string`, `result_double`, `optional_double`, `variant_string_int` | `CPLUS_ADVANCED_TYPES`, `VARIANT 2 2 0` |
| Span / Optional / StringView | already shipped in earlier stdlib work | existing gates |
| Compile-time layout inspection | `sizeof`, `_Alignof`, `offsetof`, 14 `_Static_assert` checks | `LAYOUT_INSPECTION 3 3 0` |
| RAII / defer-like guard | `scope_exit`, `file_closer` using existing C+ drop lowering | `DEFER 3 3 0` |
| Atomics | `atomic_int32`, `atomic_uint32` using `__atomic` builtins | `ATOMIC 2 2 0` |
| Units / dimensional types | `Meters`, `Seconds`, `MetersPerSecond`, `Kilometers`, `Milliseconds`, checked division | `CPLUS_ADVANCED_UNITS 5 5 0` |
| Colors / swizzle-like accessors | `ColorRGB`, `HsvColor`, `HslColor`, conversions, luminance | `CPLUS_COLOR 2 2 0` |
| SoA | `SoA3i` fixed-capacity columns, AoS-to-SoA copy | `SOA 3 3 0` |
| Math / geometry | `Vec2f`, `Vec4f`, `Point2/3`, `Rect`, `AABB`, `Sphere`, `Ray`, `Plane`, `Quaternion`, `Complex`, `Fixed` | `CPLUS_ADVANCED_TYPES` |
| No heap | All new headers are inline values; gates grep for allocator call sites | every gate |

Aggregate: `CPLUS_ADVANCED_ALL 11 11 0`.

## NOT_IMPLEMENTED (honest limits of the current compiler)

- Real `Optional<T>`, `Result<T,E>`, `Variant<T...>`, `Simd<T,N>`, `BitSet<N>`, `Vec<T,N>` templates - not supported by the current compiler and STL lowering.
- Arbitrary widths above 64 bits (e.g. `int257`) except the concrete 256-bit types - no generic multi-limb generator.
- Property-style swizzling (`color.rgba`, `vector.xyz`); accessor methods are provided instead.
- Compile-time reflection, generic type generation, field introspection, constexpr execution - needs a Clang Sema/AST frontend change.
- `defer`/`contracts`/`structured bindings`/`multiple return values`/`distinct types` keywords - new language syntax, explicitly out of scope; RAII and tagged wrappers provide equivalents.
- Architecture-specific SIMD intrinsics and saturating operations - backend work, not shipped here.
- Garbage collection or any hidden heap fallback - explicitly rejected.

## Compatibility and memory

No existing C struct, C ABI, exported symbol, `sizeof`/`alignof`, or C++ standard-library
semantics was changed. All new types live in new `.hp` headers. Nothing allocates:
the gates confirm zero `malloc`, `calloc`, `realloc`, `free` or `cplus_alloc` call sites.
Borrowed views remain non-owning.

## Verification

    CPLUS_BIN=$PWD/build/c+ sh tests/cplus_advanced/run_all.sh
    # CPLUS_ADVANCED_ALL 11 11 0

    CPLUS_BIN=$PWD/build/c+ sh tests/cplus_stl/run_all.sh
    # CPLUS_STL_ALL 214 214 0
