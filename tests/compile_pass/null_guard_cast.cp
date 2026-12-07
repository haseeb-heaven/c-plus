#include <stdlib.h>

/* Regression: a null check written as `p == (int *)0` (cast null) must be
 * recognised exactly like `!p` or `p == 0`, so the free() below is not
 * mistaken for an unreachable path and the allocation is not reported as a
 * leak on the early `return 1`. */
int main(void) {
    int *p = (int *)malloc(32);
    if (p == (int *)0)
        return 1;
    free(p);
    return 0;
}
