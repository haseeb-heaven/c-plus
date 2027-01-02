/* Issue #1115 (loop form): a managed return inside a loop block must not
 * hide the enclosing getter from the liveness guard. */
#include <stdio.h>
#include "cplus/cplus.h"

static int *g_table[4];
static int *g_zero;
static volatile int g_rel = 1;

static int *lookup_loop(int i) {
    for (int k = 0; k < 4; ++k) {
        if (k == i) {
            return g_table[k];
        }
    }
    return g_zero;
}

int main(void) {
    int *p = (int *)cplus_alloc(sizeof(int));
    if (p == NULL) return 1;
    *p = 88;
    g_table[0] = p;
    if (g_rel) {
        cplus_release(p);
    }
    printf("getter_loop=%d\n", *lookup_loop(0));
    return 0;
}
