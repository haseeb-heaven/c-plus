/* Issue #1114: a forward declaration of the callee must not be scanned as a
 * call site, or the real call never promotes the pointer parameter and the
 * dereference inside the callee loses its liveness guard. */
#include <stdio.h>
#include "cplus/cplus.h"

static volatile int g_rel = 1;

static int read_it(int *p);

static int read_it(int *p) {
    return *p;
}

int main(void) {
    int *p = (int *)cplus_alloc(sizeof(int));
    if (p == NULL) {
        return 1;
    }
    *p = 55;
    if (g_rel) {
        cplus_release(p);
    }
    printf("proto_read=%d\n", read_it(p));
    return 0;
}
