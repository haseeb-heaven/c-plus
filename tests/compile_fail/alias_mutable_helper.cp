#include <stdlib.h>

/* P0.2 mutable alias violation hidden behind pointer arguments: `p` and `q`
 * alias the same heap block, and both are passed to a helper that writes
 * through each.  Two simultaneously mutable aliases to the same owned object
 * must be rejected. */
static void fill(int *a, int *b) {
    *a = 1;
    *b = 2;
}

int main(void) {
    int *p = (int *)malloc(sizeof(int));
    if (!p)
        return 1;
    int *q = p;              /* q and p alias the same object */
    fill(p, q);              /* [CPLUS-BORROW] exclusive mutable borrow */
    free(p);
    return 0;
}
