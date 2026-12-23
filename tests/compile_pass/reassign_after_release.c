/* Releasing the old block before reassigning is the valid form. */
#include "cplus/cplus.h"

int main(void) {
    char *buf = cplus_alloc(16);
    cplus_release(buf);
    buf = cplus_alloc(32);
    cplus_release(buf);
    return 0;
}
