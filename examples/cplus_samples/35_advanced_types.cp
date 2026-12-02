// C+ advanced types demo - issue #251.
// ABI-safe inline values, checked arithmetic, geometry and result wrappers.

#include "cplus/cplus.h"
#include "stdlib/advanced_types.hp"
#include "stdlib/advanced_math.hp"
#include "stdlib/advanced_result.hp"

int main(void) {
    int7 narrow_signed = {0};
    uint13 narrow_unsigned = {0};
    int7_set(&narrow_signed, -5);
    uint13_set(&narrow_unsigned, 4095u);
    println("WIDTHS ", int7_get(&narrow_signed), " ", uint13_get(&narrow_unsigned));

    int32 sum = 0;
    int32 product = 0;
    int add_ok = int32_add_checked(2000000000, 2000000000, &sum);
    int mul_ok = int32_mul_checked(100000, 100000, &product);
    println("CHECKED ", add_ok, " ", mul_ok);

    uint16_le little = uint16_to_le(0x1234);
    uint16_be big = uint16_to_be(0x1234);
    Uuid identifier = uuid_zero();
    println("ENDIAN ", sizeof(int8), " ", sizeof(int64), " ", sizeof(intptr), " ", little, " ", big,
            " ", uuid_equal(identifier, uuid_zero()));

    Vec2f velocity = Vec2f(3.0f, 4.0f);
    Vec3d direction = Vec3d(1.0, 2.0, 2.0);
    Vec3d unit = direction.normalize();
    Quaternion rotation = Quaternion(1.0, 0.0, 0.0, 0.0);
    Complex imaginary = Complex(0.0, 1.0);
    Complex squared = imaginary.multiply(imaginary);
    println("MATH ", velocity.length(), " ", unit.x, " ", squared.real);

    Rect panel = Rect(0.0, 0.0, 10.0, 10.0);
    Point2 inside = Point2(2.0, 3.0);
    AABB first_box = AABB(Vec3d(0.0, 0.0, 0.0), Vec3d(2.0, 2.0, 2.0));
    AABB second_box = AABB(Vec3d(1.0, 1.0, 1.0), Vec3d(3.0, 3.0, 3.0));
    RGBA8 pixel = RGBA8(10, 20, 30, 255);
    ColorF linear_base = ColorF(0.5f, 0.5f, 0.5f, 1.0f);
    ColorF linear = linear_base.to_linear();
    RGB8 pixel_rgb = pixel.rgb();
    println("GEOM ", panel.contains(inside), " ", first_box.intersects(second_box), " ",
            pixel_rgb.luminance(), " ", linear.r);

    result_int success = result_int_ok(42);
    int payload = 0;
    success.get(&payload);
    result_string_value greeting = result_string_value_ok("cplus");
    variant_int_string choice = variant_int_string_from_text("advanced");
    soa_int columns = soa_int();
    columns.push(7, 3.5);
    println("SAFE ", success.is_ok(), " ", payload, " ", greeting.get(), " ", choice.kind(), " ",
            columns.len(), " ", columns.key_at(0));

    return 0;
}
