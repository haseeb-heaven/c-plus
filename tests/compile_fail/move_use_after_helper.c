/* A callee that moves its pointer parameter out takes ownership at the call
 * site, so the caller's pointer is moved afterwards. */
#include "cplus/cplus.h"

static int *pass_on(int *p) { return cplus_move(p); }

int main(void) {
    int *p = cplus_alloc(sizeof(int));
    int *q = pass_on(p);
    *p = 1;
    cplus_release(q);
    return 0;
}
