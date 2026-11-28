/* C+_042_RuntimeBounds.cp - SAFETY FEATURE: runtime bounds check for an
 * index that is only known while the program runs. cplus_check_index()
 * validates the runtime value before the subscript; an out-of-range value
 * aborts via cplus_fatal rather than reading outside the array.
 * Build: c+ <file> --default --sanitize=none -o /tmp/syn
 * Expected stdout (exact):
 *   BOUNDS index 2 value 30
 */
#include "cplus/cplus.h"

static size_t choose_runtime_index(void) {
    volatile size_t selected_index = 2;
    return selected_index;
}

int main(void) {
    int sample_values[] = {10, 20, 30, 40};
    size_t runtime_index = choose_runtime_index();
    size_t checked_index = cplus_check_index(runtime_index, sample_values.len,
                                             __FILE__, __LINE__,
                                             "sample_values");
    println("BOUNDS index", checked_index, "value",
          sample_values[checked_index]);
    return 0;
}
