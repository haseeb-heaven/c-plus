/* Negative control for getter_if: the same nested-return getter while the
 * allocation is live must print the live value. */
#include <stdio.h>
#include "cplus/cplus.h"

static int *g_table[4];
static int *g_zero;

static int *lookup(int i) {
    if (i >= 0) {
        return g_table[i];
    }
    return g_zero;
}

int main(void) {
    int *p = (int *)cplus_alloc(sizeof(int));
    if (p == NULL) return 1;
    *p = 77;
    g_table[0] = p;
    int v = *lookup(0);
    printf("getter_if_live=%d\n", v);
    cplus_release(p);
    return 0;
}
