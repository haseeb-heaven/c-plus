/* Releasing a named interior pointer is not a release of its block: the
 * argument is offset into the allocation, exactly like `free(p + k)`. */
#include "cplus/cplus.h"

int main(void) {
    int *p = cplus_alloc(4 * sizeof(int));
    int *mid = p + 2;
    cplus_release(mid);
    cplus_release(p);
    return 0;
}
