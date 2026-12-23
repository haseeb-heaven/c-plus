/* Releasing the base pointer after writing through an interior view is valid,
 * and a name that was interior in another function stays releasable here. */
#include "cplus/cplus.h"

static void offset_only(void) {
    char *buf = cplus_alloc(16);
    char *mid = buf + 4;
    *mid = 'x';
    cplus_release(buf);
}

int main(void) {
    char *buf = cplus_alloc(16);
    char *mid = buf;
    *mid = 'y';
    cplus_release(mid);
    offset_only();
    return 0;
}
