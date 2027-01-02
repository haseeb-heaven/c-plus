/* Provably-live fast path: a plain allocate/use/release function has no
 * pointer crossing a call or table boundary, so the lowering must not emit
 * any CPLUS_LIVE guard. */
#include <stdio.h>
#include "cplus/cplus.h"

int main(void) {
    int *p = (int *)cplus_alloc(sizeof(int));
    if (p == NULL) {
        return 1;
    }
    *p = 41;
    int v = *p + 1;
    printf("plain=%d\n", v);
    cplus_release(p);
    return 0;
}
