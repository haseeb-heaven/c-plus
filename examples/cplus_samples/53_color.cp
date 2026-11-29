// C+ advanced color conversion demo - issue #251.
// Inline value types, swizzle-like accessor methods and deterministic
// channel arithmetic.  All printed channels are rounded to integers.

#include "cplus/cplus.h"
#include "stdlib/advanced_color.hp"

int main(void) {
    ColorRGB coral = ColorRGB(1.0, 0.5, 0.);
    ColorRGB coral_reversed = coral.bgr();
    println("RGB_ACCESSORS ", color_channel_percent(coral.red()), " ",
            color_channel_percent(coral.green()), " ",
            color_channel_percent(coral.blue()), " ",
            color_channel_percent(coral_reversed.red()), " ",
            color_channel_percent(coral_reversed.blue()));

    ColorHSV coral_hsv = rgb_to_hsv(&coral);
    ColorRGB coral_roundtrip = hsv_to_rgb(&coral_hsv);
    println("HSV_CONVERSION ", color_round_degrees(coral_hsv.hue()), " ",
            color_channel_percent(coral_hsv.saturation()), " ",
            color_channel_percent(coral_hsv.value()), " ",
            color_channel_percent(coral_roundtrip.red()), " ",
            color_channel_percent(coral_roundtrip.green()), " ",
            color_channel_percent(coral_roundtrip.blue()));

    ColorRGB steel_blue = ColorRGB(0.25, 0.5, 1.0);
    ColorHSV blue_hsv = rgb_to_hsv(&steel_blue);
    ColorRGB blue_roundtrip = hsv_to_rgb(&blue_hsv);
    ColorHSL blue_hsl = hsv_to_hsl(&blue_hsv);
    println("BLUE_CONVERSION ", color_round_degrees(blue_hsv.hue()), " ",
            color_channel_percent(blue_roundtrip.red()), " ",
            color_channel_percent(blue_roundtrip.green()), " ",
            color_channel_percent(blue_roundtrip.blue()), " ",
            color_round_degrees(blue_hsl.hue()), " ",
            color_channel_percent(blue_hsl.saturation()), " ",
            color_channel_percent(blue_hsl.lightness()));

    ColorRGB neutral_grey = ColorRGB(0.5, 0.5, 0.5);
    ColorHSV grey_hsv = rgb_to_hsv(&neutral_grey);
    ColorRGB grey_roundtrip = hsv_to_rgb(&grey_hsv);
    println("GREY_CASE ", color_round_degrees(grey_hsv.hue()), " ",
            color_channel_percent(grey_hsv.saturation()), " ",
            color_channel_percent(grey_roundtrip.red()), " ",
            color_channel_percent(grey_roundtrip.green()), " ",
            color_channel_percent(grey_roundtrip.blue()));

    println("LUMINANCE ", color_channel_percent(luminance(&coral)), " ",
            color_channel_percent(luminance(&steel_blue)), " ",
            color_channel_percent(luminance(&neutral_grey)), " ",
            color_channel_percent(coral.luminance()));

    ColorHSV red_source = ColorHSV(0.0, 1.0, 1.0);
    ColorHSV green_source = ColorHSV(120.0, 1.0, 1.0);
    ColorHSV blue_source = ColorHSV(240.0, 1.0, 1.0);
    ColorRGB pure_red = hsv_to_rgb(&red_source);
    ColorRGB pure_green = hsv_to_rgb(&green_source);
    ColorRGB pure_blue = hsv_to_rgb(&blue_source);
    println("PRIMARY_COLORS ", color_channel_percent(pure_red.red()), " ",
            color_channel_percent(pure_red.green()), " ",
            color_channel_percent(pure_red.blue()), " ",
            color_channel_percent(pure_green.green()), " ",
            color_channel_percent(pure_blue.blue()));

    println("SIZEOF ", sizeof(ColorRGB), " ", sizeof(ColorHSV), " ", sizeof(ColorHSL));
    return 0;
}
