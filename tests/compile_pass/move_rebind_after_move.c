/* A moved-from pointer reassigned to a fresh allocation is live again. */
#include "cplus/cplus.h"

int main(void) {
    int *p = cplus_alloc(sizeof(int));
    int *q = cplus_move(p);
    p = cplus_alloc(sizeof(int));
    *p = 1;
    cplus_release(p);
    cplus_release(q);
    return 0;
}
