/* C+ CTL: map translation unit. */
#include "stdlib/ctl/map.hp"

size_t cplus_ctl_map_hash_fn(const void *data, size_t len) {
    return cplus_ctl_map_hash_bytes(data, len);
}

int cplus_ctl_map_equal_fn(const void *a, const void *b, size_t len) {
    return cplus_ctl_map_bytes_equal(a, b, len);
}
