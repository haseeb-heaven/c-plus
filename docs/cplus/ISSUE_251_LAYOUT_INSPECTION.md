# Issue #251 - Compile-Time Layout Inspection in C+

Scope: honest, verifiable layout inspection using the C+ compiler that is
actually shipped, with no compiler changes and no new language syntax.
This document describes what works today and what is explicitly
NOT_IMPLEMENTED.  See `ISSUE_251_ADVANCED_TYPES.md` for the type subset itself.

## What is feasible today (verified, no compiler changes)

The C+ compiler accepts the standard C11/C++-shaped compile-time operators on
the new advanced types.  All of the following were confirmed by building and
running `examples/cplus_samples/49_layout_inspection.cp` with the shipped
`build-alpha/c+` binary and by `tests/cplus_advanced/run_layout.sh`:

| Operator | Spelling used | Purpose | Verified on |
| --- | --- | --- | --- |
| Size query | `sizeof(Type)` | Exact byte size of an inline value type | `Vec2f`, `AABB`, `Uuid`, `result_int`, `soa_int`, narrow bit-field types |
| Alignment query | `_Alignof(Type)` | Required alignment of a type | `Vec2f`=4, `Uuid`=1, `AABB`=8 |
| Field offset | `offsetof(Type, field)` | Byte offset of a named member from the start of the object | `Vec2f.y`=4, `AABB.maximum`=24, `variant_int_string.text`=8 |
| Compile-time assertion | `_Static_assert(expr, "msg")` | Fold the expression during compilation and fail the build if false | 14 assertions covering size, alignment and offsets |

These operators are constexpr-by-construction: a failed `_Static_assert` is a
compile error, so the golden values are enforced at build time rather than
trusting a runtime print.  The example also prints the same values at runtime
so the gate can compare them against a checked-in golden file.

### Exact values currently enforced

- `sizeof(Vec2f)=8`, `_Alignof(Vec2f)=4`, `offsetof(Vec2f,x)=0`, `offsetof(Vec2f,y)=4`.
- `sizeof(Vec4f)=16`, `offsetof(Vec4f,w)=12`.
- `sizeof(AABB)=48`, `offsetof(AABB,maximum)=24`.
- `sizeof(Uuid)=16`, `_Alignof(Uuid)=1`, `offsetof(Uuid,bytes)=0`.
- `sizeof(result_int)=8`, `offsetof(result_int,has_value)=4`.
- `sizeof(variant_int_string)=136`, offsets: tag=0, integer=4, text=8.
- `sizeof(soa_int)=776`, `offsetof(soa_int,used)=768`.
- Narrow bit-field types: `sizeof(int7)=4`, `sizeof(uint13)=4`;
  packed wire variants `sizeof(int24_packed)=3`, `sizeof(uint55_packed)=7`.

These numbers describe the current host ABI (LP64, little-endian) and the
current inline-value definitions in `stdlib/advanced_*.hp`.  They are not a
portability promise for other targets; the gate is intentionally exact so a
layout change is caught instead of silently accepted.

### C+ class members are inspectable

The advanced math and result types use C+ `class` syntax with members that are
public by default in this dialect.  `offsetof` on those members compiles and
produces the same offsets as the equivalent plain C struct, so the C ABI and
`sizeof`/`alignof` of standard C types are untouched.  No wrapper, side table
or metadata was added to make this work.

## NOT_IMPLEMENTED (true reflection and friends)

The following do **not** work and were not faked in this change:

- **True reflection.** There is no way to enumerate the members or methods of
  a type, query a type name at runtime, or obtain a type object.  Only a field
  whose name is written literally in the source can be passed to `offsetof`.
- **Field introspection.** No field count, field type query, field iteration,
  or attribute/annotation lookup.  `offsetof` needs a compile-time field name;
  it cannot be driven by an index or a string.
- **Generic / programmatic layout queries.** No `layout_of<T>`, no
  `sizeof_fields(T)`, no template parameterisation over a type to inspect it.
  Generic type generation is still NOT_IMPLEMENTED (no template parser).
- **C++-style `alignof`.** The bare `alignof(Type)` spelling is rejected by
  the current compiler (`undeclared function 'alignof'`).  Use the C11
  `_Alignof(Type)` spelling, which is verified above.  `alignas` and
  explicit over-alignment of new types are not exercised here.
- **constexpr execution.** There is no user-writable compile-time function
  evaluation: no `constexpr` functions, no constant-expression loops, no
  compile-time string manipulation, and no `constexpr if`.  `sizeof`,
  `_Alignof`, `offsetof` and integer arithmetic inside `_Static_assert` are
  folded by the compiler, but a helper function used in a constant expression
  is not evaluated at compile time.
- **Automatic field-offset generation.** No macro or builtin generates the
  offset table from a type declaration; each `offsetof` call is written by
  hand in the example.
- **Bit-field introspection.** The width of a bit-field is known only from the
  source declaration; there is no operator to query it, and the narrow types
  expose it through `*_get`/`*_set` accessors instead.

Implementing any of the above would require a Clang Sema/AST frontend change;
this task deliberately made **no compiler changes**.

## Verification

    CPLUS_BIN=/path/to/c+ sh tests/cplus_advanced/run_layout.sh
    # LAYOUT_INSPECTION 3 3 0

    "$CPLUS_BIN" -I. examples/cplus_samples/49_layout_inspection.cp -o /tmp/layout_demo
    /tmp/layout_demo
    # prints the exact NARROW/VEC2F/VEC4F/GEOM/QUAT/COLOR/UUID/RESULT/VARIANT/SOA lines

The gate is POSIX `sh`, uses `set -u`, cleans its temporary directory with a
trap, honours `CPLUS_BIN` (falling back to `build-alpha/c+`), compares stdout
byte-for-byte with `expected_layout/49_layout_inspection.out`, rejects any
stderr output, and counts as a separate case that at least 14
`_Static_assert` lines are present in the example.  No test or warning is
silenced and no allocator call site is involved.
