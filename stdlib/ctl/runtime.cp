/* C+ CTL: runtime translation unit. */
#include "stdlib/ctl/runtime.hp"

int cplus_ctl_runtime_active_policy(void) {
    return cplus_stl_ctl_current;
}

void cplus_ctl_runtime_require_fn(int condition, const char *message) {
    cplus_stl_require(condition, message);
}
