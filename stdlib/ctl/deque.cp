/* C+ CTL: deque translation unit. */
#include "stdlib/ctl/deque.hp"

CPLUS_CTL_DEQUE_DEFINE(int, cplus_ctl_deque_i32, data_stack)

void cplus_ctl_deque_check_bounds(size_t index, size_t length) {
    cplus_ctl_deque_bounds_check(index, length);
}

size_t cplus_ctl_deque_grow_cap(size_t cur) {
    return cplus_ctl_deque_next_cap(cur);
}
