/* C+ CTL: string translation unit. */
#include "stdlib/ctl/string.hp"

int cplus_ctl_string_is_space(int ch) {
    return isspace((unsigned char)ch) != 0;
}

size_t cplus_ctl_string_length_fn(cplus_stl_string_state *state) {
    return cplus_stl_string_size(state);
}
