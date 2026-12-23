/* Interior pointer of a live allocation is valid and must keep compiling. */
#include "cplus/cplus.h"

int main(void) {
    int *p = cplus_alloc(4 * sizeof(int));
    int *r = p + 2;
    *r = 7;
    r[1] = 9;
    if (p[2] != 7)
        return 1;
    cplus_release(p);
    return 0;
}
