/* Using the moved-from pointer after cplus_move is a use-after-move: the
 * moved-from handle is zeroed and ownership is with the destination. */
#include "cplus/cplus.h"

int main(void) {
    int *p = cplus_alloc(sizeof(int));
    int *q = cplus_move(p);
    *p = 1;
    cplus_release(q);
    return 0;
}
