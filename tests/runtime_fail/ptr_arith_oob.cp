#include <stdio.h>
#include <stdlib.h>

/* P0.3 pointer bounds: a constant out-of-range offset is rejected at compile
 * time, but an offset only known at run time (`*(p + n)`) must still be
 * caught.  The `p[i]` form is bounds-checked; this exercises the
 * pointer-arithmetic form `q = p + n; *q` against a heap block whose element
 * count is provable. */
int main(int argc, char **argv) {
    (void)argv;
    int *p = (int *)malloc(4 * sizeof(int));
    if (p == (int *)0)
        return 1;
    int offset = argc + 9;   /* run-time value: 10, outside [0, 4) */
    int *q = p + offset;     /* out-of-bounds pointer formation */
    *q = 1;
    free(p);
    return 0;
}
