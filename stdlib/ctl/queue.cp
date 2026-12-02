/* C+ CTL: queue translation unit. */
#include "stdlib/ctl/queue.hp"

CPLUS_CTL_QUEUE_DEFINE(int, cplus_ctl_queue_i32, data_stack)

void cplus_ctl_queue_check_nonempty(size_t length) {
    cplus_stl_require(length > 0u, "queue empty");
}
