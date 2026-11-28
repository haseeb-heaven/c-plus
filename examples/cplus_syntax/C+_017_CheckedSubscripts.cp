/* C+_017_CheckedSubscripts.cp - ADVANCED: explicit cplus_check_index and
 * cplus_check_bounds guards before a raw subscript and a byte-range read.
 * Build: c+ <file> --default --sanitize=none -o /tmp/syn
 * Expected stdout (exact):
 *   index 2 -> 70
 *   bounds 8 of 16 ok
 */
#include "cplus/cplus.h"

int main(void) {
    int sample_values[] = {10, 40, 70, 100};
    size_t element_index = 2;
    size_t checked_index = cplus_check_index(element_index, sample_values.len,
                                            __FILE__, __LINE__, "sample_values");

    println("index", checked_index, "->", sample_values[checked_index]);

    size_t byte_count = sizeof(sample_values);
    cplus_check_bounds(sample_values, byte_count, 8u, __FILE__, __LINE__,
                       "sample_values[2]");
    println("bounds", 8u, "of", byte_count, "ok");
    return 0;
}
