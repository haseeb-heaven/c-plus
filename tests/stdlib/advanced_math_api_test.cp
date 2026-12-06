/* Coverage test for the CORE value-type headers that cannot share a TU with
 * advanced_api_test.cp: advanced_color/math/simd each define a Vec2d/ColorRGB
 * companion of the same name in another header, so they are exercised here in
 * isolation.  Real invocations only. */
#include <stdio.h>
#include "cplus/cplus.h"
#include "stdlib/advanced_color.hp"
#include "stdlib/advanced_math.hp"
#include "stdlib/advanced_simd.hp"

static int checks = 0;
static int failures = 0;
static void ck(int cond, const char *tag) {
    checks++;
    if (!cond) { failures++; printf("FAIL %s\n", tag); }
}

int main(void) {
    /* advanced_color.hp */
    {
        ColorRGB base = ColorRGB(0.5, 0.25, 0.125);
        ColorRGB swapped = base.rgb();
        ColorRGB reversed = base.bgr();
        HsvColor hsv;
        HslColor hsl;
        HsvColor roundtrip;
        ColorRGB back;
        ck(base.red() == 0.5 && base.green() == 0.25 && base.blue() == 0.125,
           "color_channels");
        ck(swapped.red() == 0.5, "color_rgb");
        ck(reversed.red() == 0.125, "color_bgr");
        ck(base.luminance() > 0.0, "color_method_luminance");
        ck(luminance(&base) > 0.0, "color_luminance");
        ck(color_channel_percent(0.5) == 50, "color_channel_percent");
        ck(color_round_degrees(10.4) == 10 && color_round_degrees(-10.4) == -10,
           "color_round_degrees");
        hsv = rgb_to_hsv(&base);
        roundtrip = hsv.hsv();
        ck(roundtrip.value() == hsv.value(), "color_hsv");
        back = hsv_to_rgb(&hsv);
        ck(back.red() >= 0.0, "color_hsv_to_rgb");
        hsl = hsv_to_hsl(&hsv);
        HslColor hsl_copy = hsl.hsl();
        ck(hsl_copy.hue() >= 0.0, "color_hsl");
    }

    /* advanced_math.hp */
    {
        Vec4f v = Vec4f(1.0f, 2.0f, 3.0f, 4.0f);
        Vec4f w = Vec4f(1.0f, 1.0f, 1.0f, 1.0f);
        Vec4f vsum = v.add(w);
        Point2 origin = Point2(0.0, 0.0);
        Point2 far = Point2(3.0, 4.0);
        Point3 p0 = Point3(0.0, 0.0, 0.0);
        Point3 p1 = Point3(1.0, 2.0, 2.0);
        Rect rect = Rect(0.0, 0.0, 10.0, 10.0);
        AABB first = AABB(Vec3d(0.0, 0.0, 0.0), Vec3d(1.0, 1.0, 1.0));
        AABB second = AABB(Vec3d(0.5, 0.5, 0.5), Vec3d(2.0, 2.0, 2.0));
        Sphere sphere = Sphere(Point3(0.0, 0.0, 0.0), 2.0);
        Ray ray = Ray(Point3(0.0, 0.0, 0.0), Vec3d(1.0, 0.0, 0.0));
        Plane plane = Plane(Vec3d(1.0, 0.0, 0.0), 0.0);
        Quaternion qa = Quaternion(1.0, 0.0, 0.0, 0.0);
        Quaternion qb = Quaternion(0.0, 1.0, 0.0, 0.0);
        Quaternion qp = qa.multiply(qb);
        Complex ca = Complex(1.0, 2.0);
        Complex cb = Complex(3.0, 4.0);
        Complex cm = ca.multiply(cb);
        Fixed fx = Fixed(1024, 10);
        RGB8 rgb = RGB8(10, 20, 30);
        RGBA8 rgba = RGBA8(10, 20, 30, 255);
        RGB8 from_rgba = rgba.rgb();
        ColorF cf = ColorF(0.5f, 0.5f, 0.5f, 1.0f);
        ColorF linear = cf.to_linear();
        ColorHSV chsv = ColorHSV(120.0, 1.0, 1.0);
        ColorHSL chsl = ColorHSL(120.0, 1.0, 0.5);
        ck(vsum.dot(w) > 0.0f && v.dot(w) > 0.0f, "math_vec4f");
        ck(origin.distance_to(far) == 5.0, "math_point2_distance");
        ck(p0.distance_to(p1) == 3.0, "math_point3_distance");
        ck(rect.contains(Point2(1.0, 1.0)) == 1, "math_rect");
        ck(first.intersects(second) == 1, "math_aabb");
        ck(sphere.contains(Point3(0.5, 0.0, 0.0)) == 1, "math_sphere");
        ck(ray.at_distance(2.0).x == 2.0, "math_ray");
        ck(plane.distance_to(Point3(2.0, 0.0, 0.0)) == 2.0, "math_plane");
        Quaternion qq = qa.multiply(qb);
        ck(qq.w >= -1.0 && qq.w <= 1.0 && qp.w >= -1.0 && qp.w <= 1.0,
           "math_quaternion");
        ck(cm.real == 1.0 * 3.0 - 2.0 * 4.0, "math_complex");
        ck(fx.to_double() == 1.0, "math_fixed");
        ck(rgb.luminance() > 0.0 && from_rgba.luminance() > 0.0, "math_rgb8");
        ck(linear.a == 1.0f, "math_colorf");
        ck(chsv.hue_value() == 120.0 && chsl.lightness_value() == 0.5,
           "math_colorhsv_hsl");
    }

    /* advanced_simd.hp */
    {
        Simd4i vi = Simd4i();
        Simd4i vi2 = simd4i_from_lanes(1, 2, 3, 4);
        Simd4i mask = simd4i_from_lanes(-1, 0, -1, 0);
        Simd4i vprod;
        Simd4i vpick;
        Simd4f vf = Simd4f();
        Simd4f vf2 = simd4f_from_lanes(1.0f, 2.0f, 3.0f, 4.0f);
        Simd4f fprod;
        Simd4f fpick;
        vi.from_lanes(1, 1, 1, 1);
        vf.from_lanes(1.0f, 1.0f, 1.0f, 1.0f);
        vprod = vi.multiply(vi2);
        vpick = vi.select(mask, vi2);
        fprod = vf.multiply(vf2);
        fpick = vf.select(mask, vf2);
        ck(vi2.lane(0) == 1 && vi2.horizontal_sum() == 10, "simd4i_shape");
        ck(vprod.lane(0) == 1, "simd4i_multiply");
        ck(vpick.lane(0) == 1 && vpick.lane(1) == 2, "simd4i_select");
        ck(vf2.lane(0) == 1.0f && vf2.horizontal_sum() == 10.0f, "simd4f_shape");
        ck(fprod.lane(0) == 1.0f, "simd4f_multiply");
        ck(fpick.lane(0) == 1.0f && fpick.lane(1) == 2.0f, "simd4f_select");
    }

    printf("ADVANCED_MATH_API %d %d\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
