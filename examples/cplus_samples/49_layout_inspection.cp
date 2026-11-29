// C+ compile-time layout inspection example - issue #251.
// Honest subset: sizeof, _Alignof, offsetof and _Static_assert on the new
// advanced types.  This is NOT reflection: no field iteration, no type
// metadata, no constexpr execution.  See docs/cplus/ISSUE_251_LAYOUT_INSPECTION.md.

#include <stddef.h>
#include "cplus/cplus.h"
#include "stdlib/advanced_types.hp"
#include "stdlib/advanced_math.hp"
#include "stdlib/advanced_result.hp"

/* Compile-time checks: every line is folded by the compiler, not at runtime. */
_Static_assert(sizeof(Vec2f) == 8, "Vec2f must be two 32-bit floats");
_Static_assert(_Alignof(Vec2f) == 4, "Vec2f alignment must match float");
_Static_assert(offsetof(Vec2f, x) == 0, "Vec2f x offset");
_Static_assert(offsetof(Vec2f, y) == 4, "Vec2f y offset");
_Static_assert(sizeof(AABB) == 48, "AABB must be two Vec3d values");
_Static_assert(offsetof(AABB, maximum) == 24, "AABB maximum offset");
_Static_assert(sizeof(Uuid) == 16, "Uuid must be 16 inline bytes");
_Static_assert(_Alignof(Uuid) == 1, "Uuid must be byte-aligned");
_Static_assert(offsetof(Uuid, bytes) == 0, "Uuid bytes offset");
_Static_assert(sizeof(result_int) == 8, "result_int must be two ints");
_Static_assert(offsetof(result_int, has_value) == 4, "result_int tag offset");
_Static_assert(sizeof(variant_int_string) == 136, "variant_int_string size");
_Static_assert(offsetof(variant_int_string, text) == 8, "variant text offset");
_Static_assert(sizeof(soa_int) == 776, "soa_int size");
_Static_assert(offsetof(soa_int, used) == 768, "soa_int used offset");

int main(void) {
    println("NARROW ", sizeof(int7), " ", sizeof(uint13), " ",
            sizeof(int24_packed), " ", sizeof(uint55_packed));

    println("VEC2F ", sizeof(Vec2f), " ", _Alignof(Vec2f), " ",
            offsetof(Vec2f, x), " ", offsetof(Vec2f, y));
    println("VEC4F ", sizeof(Vec4f), " ", _Alignof(Vec4f), " ",
            offsetof(Vec4f, w));

    println("GEOM ", sizeof(Point2), " ", sizeof(Rect), " ",
            offsetof(Rect, width), " ", sizeof(AABB), " ",
            offsetof(AABB, maximum));
    println("QUAT ", sizeof(Quaternion), " ", offsetof(Quaternion, z), " ",
            sizeof(Complex));
    println("COLOR ", sizeof(RGB8), " ", sizeof(RGBA8), " ",
            offsetof(RGBA8, a), " ", sizeof(ColorF));
    println("UUID ", sizeof(Uuid), " ", _Alignof(Uuid), " ",
            offsetof(Uuid, bytes));

    println("RESULT ", sizeof(result_int), " ",
            offsetof(result_int, has_value), " ", sizeof(result_string_value),
            " ", offsetof(result_string_value, has_value));
    println("VARIANT ", sizeof(variant_int_string), " ",
            offsetof(variant_int_string, tag), " ",
            offsetof(variant_int_string, integer), " ",
            offsetof(variant_int_string, text));
    println("SOA ", sizeof(soa_int), " ", offsetof(soa_int, values), " ",
            offsetof(soa_int, used));
    return 0;
}
