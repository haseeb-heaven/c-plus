/* C+ CTL: doubly-linked list translation unit. */
#include "stdlib/ctl/list.hp"

CPLUS_CTL_LIST_DEFINE(int, cplus_ctl_list_i32, data_stack)

size_t cplus_ctl_list_node_size(size_t elem_size) {
    return sizeof(void*) * 2u + elem_size;
}
