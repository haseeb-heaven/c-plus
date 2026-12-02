/* C+ CTL: set translation unit. */
#include "stdlib/ctl/set.hp"

CPLUS_CTL_SET_DEFINE(int, cplus_ctl_set_i32, data_stack)

size_t cplus_ctl_set_hash_fn(const void *data, size_t len) {
    return cplus_ctl_set_hash_bytes(data, len);
}
