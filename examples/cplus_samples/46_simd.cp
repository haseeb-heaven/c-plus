// C+ fixed-width SIMD demo - issue #251.
// Simd4i / Simd4f are inline four-lane values with explicit bounds checks.

#include "cplus/cplus.h"
#include "stdlib/advanced_simd.hp"

int main(void) {
    Simd4i left_integer = simd4i_from_lanes(1, 2, 3, 4);
    Simd4i right_integer = simd4i_from_lanes(10, 20, 30, 40);

    Simd4i sum_integer = left_integer.add(right_integer);
    Simd4i difference_integer = right_integer.subtract(left_integer);
    Simd4i product_integer = left_integer.multiply(right_integer);

    println("INT_ADD ", sum_integer.lane(0), " ", sum_integer.lane(1),
            " ", sum_integer.lane(2), " ", sum_integer.lane(3));
    println("INT_SUB ", difference_integer.lane(0), " ",
            difference_integer.lane(1), " ", difference_integer.lane(2),
            " ", difference_integer.lane(3));
    println("INT_MUL ", product_integer.lane(0), " ",
            product_integer.lane(1), " ", product_integer.lane(2),
            " ", product_integer.lane(3));
    println("INT_SUM ", sum_integer.horizontal_sum());

    Simd4i selection_mask = simd4i_from_lanes(1, 0, 1, 0);
    Simd4i selected_integer = sum_integer.select(selection_mask, right_integer);
    println("INT_SEL ", selected_integer.lane(0), " ",
            selected_integer.lane(1), " ", selected_integer.lane(2),
            " ", selected_integer.lane(3));

    // Out-of-range lane requests return zero instead of touching memory.
    println("INT_OOB ", left_integer.lane(-1), " ", left_integer.lane(4));

    Simd4f left_float = simd4f_from_lanes(1.0f, 2.0f, 3.0f, 4.0f);
    Simd4f right_float = simd4f_from_lanes(0.5f, 1.5f, 2.0f, 0.25f);

    Simd4f sum_float = left_float.add(right_float);
    Simd4f difference_float = left_float.subtract(right_float);
    Simd4f product_float = left_float.multiply(right_float);

    println("FLT_ADD ", sum_float.lane(0), " ", sum_float.lane(1),
            " ", sum_float.lane(2), " ", sum_float.lane(3));
    println("FLT_SUB ", difference_float.lane(0), " ",
            difference_float.lane(1), " ", difference_float.lane(2),
            " ", difference_float.lane(3));
    println("FLT_MUL ", product_float.lane(0), " ",
            product_float.lane(1), " ", product_float.lane(2),
            " ", product_float.lane(3));
    println("FLT_SUM ", sum_float.horizontal_sum());

    Simd4f selected_float = sum_float.select(selection_mask, right_float);
    println("FLT_SEL ", selected_float.lane(0), " ",
            selected_float.lane(1), " ", selected_float.lane(2),
            " ", selected_float.lane(3));

    return 0;
}
