/* C+_041_CompileTimeBounds.cp - SAFETY DIAGNOSTIC: compile-time
 * out-of-bounds rejection under --default. A provable constant subscript is
 * rejected before code generation with [CPLUS-BOUNDS]; it never reaches the
 * runtime. CHECK-ONLY: this snippet is fed to 'c+ check', never linked.
 *
 *   c+ check --default examples/cplus_syntax/C+_041_CompileTimeBounds.cp
 */
#include "cplus/cplus.h"

int main(void) {
    int sample_values[3] = {11, 22, 33};
    size_t out_of_range_index = 5;
    return sample_values[out_of_range_index];
}
