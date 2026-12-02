/* C+ CTL: stack translation unit. */
#include "stdlib/ctl/stack.hp"

CPLUS_CTL_STACK_DEFINE(int, cplus_ctl_stack_i32, data_stack)

void cplus_ctl_stack_check_nonempty(size_t length) {
    cplus_stl_require(length > 0u, "stack empty");
}
