/* Interior pointer of a released allocation: `r = p + k` stays dangling when
 * the owner is released, so the write through r is a use-after-free. */
#include "cplus/cplus.h"

int main(void) {
    int *p = cplus_alloc(4 * sizeof(int));
    int *r = p + 2;
    cplus_release(p);
    *r = 3;
    return 0;
}
