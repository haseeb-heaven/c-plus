/* Negative control for getter_loop: the same loop-nested getter while the
 * allocation is live must print the live value. */
#include <stdio.h>
#include "cplus/cplus.h"

static int *g_table[4];
static int *g_zero;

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
    int v = *lookup_loop(0);
    printf("getter_loop_live=%d\n", v);
    cplus_release(p);
    return 0;
}
