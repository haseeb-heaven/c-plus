/* The destination of a move is the live handle and must keep compiling. */
#include "cplus/cplus.h"

static int *pass_on(int *p) { return cplus_move(p); }

int main(void) {
    int *p = cplus_alloc(sizeof(int));
    int *q = pass_on(p);
    *q = 1;
    cplus_release(q);
    return 0;
}
