#include <stdlib.h>

/* P0.3 compile-pass: legitimate in-bounds pointer arithmetic with a run-time
 * index must compile and run without a false out-of-bounds report.  Forming an
 * in-bounds pointer (index within [0, count]) is valid. */
int main(int argc, char **argv) {
    (void)argv;
    int *p = (int *)malloc(8 * sizeof(int));
    if (!p)
        return 1;
    int pick = argc % 8;      /* run-time in-range index */
    int *q = p + pick;        /* in-bounds pointer formation */
    *q = 5;
    int v = *q;
    free(p);
    if (v != 5)
        return 2;
    return 0;
}
