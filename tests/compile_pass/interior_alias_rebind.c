/* An interior pointer rebound to a fresh allocation is live again: releasing
 * the old owner must not resurrect its release state. */
#include "cplus/cplus.h"

int main(void) {
    char *p = cplus_alloc(16);
    char *mid = p + 4;
    cplus_release(p);
    mid = cplus_alloc(16);
    mid[0] = 'x';
    cplus_release(mid);
    return 0;
}
