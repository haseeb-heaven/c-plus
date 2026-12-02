/* C+ CTL: fixed-size array translation unit. */
#include "stdlib/ctl/array.hp"

void cplus_ctl_array_check_bounds(size_t index, size_t capacity) {
    cplus_ctl_array_bounds_check(index, capacity);
}

int cplus_ctl_array_copy_fn(void *dst, size_t dst_cap, const void *src,
                            size_t count, size_t elem_size) {
    return cplus_ctl_array_copy_checked(dst, dst_cap, src, count, elem_size);
}
