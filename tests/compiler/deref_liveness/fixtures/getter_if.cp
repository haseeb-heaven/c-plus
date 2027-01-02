/* Issue #1115: the getter's managed return sits inside an if block, so the
 * getter must still be recognised and its call result guarded. */
#include <stdio.h>
#include "cplus/cplus.h"

static int *g_table[4];
static int *g_zero;
static volatile int g_rel = 1;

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
    if (g_rel) {
        cplus_release(p);
    }
    printf("getter_if=%d\n", *lookup(0));
    return 0;
}
