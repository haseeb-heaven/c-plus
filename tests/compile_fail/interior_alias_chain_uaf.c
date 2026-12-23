/* Interior view with a run-time offset, then a copy of that view. Both stay
 * dangling when the owner is released, so the write is a use-after-free. */
#include "cplus/cplus.h"

int main(void) {
    char *p = cplus_alloc(64);
    int n = 8;
    char *r = p + n;
    char *s = r;
    cplus_release(p);
    s[0] = 'x';
    return 0;
}
