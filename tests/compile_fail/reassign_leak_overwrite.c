/* Overwriting the only handle to a live allocation loses it: the block is
 * leaked when the name is reassigned without being released. */
#include "cplus/cplus.h"

int main(void) {
    char *buf = cplus_alloc(16);
    buf = cplus_alloc(32);
    cplus_release(buf);
    return 0;
}
