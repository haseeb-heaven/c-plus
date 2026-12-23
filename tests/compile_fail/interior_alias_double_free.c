/* Releasing the owner and then its interior pointer frees twice. */
#include "cplus/cplus.h"

int main(void) {
    int *p = cplus_alloc(4 * sizeof(int));
    int *r = p + 2;
    cplus_release(p);
    cplus_release(r);
    return 0;
}
