/* C+ CTL: vector translation unit. */
#include "stdlib/ctl/vector.hp"

CPLUS_STL_VECTOR_DEFINE(int, cplus_ctl_vec_i32, data_stack)

size_t cplus_ctl_vector_next_cap(size_t current_cap) {
    if (current_cap == 0u) return 4u;
    if (current_cap > (size_t)-1 / 2u) return current_cap;
    return current_cap * 2u;
}
