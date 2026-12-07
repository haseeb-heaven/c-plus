#include "stdlib/safe/safe_c.h"

/* calloc_s(count, size) allocates count*size bytes; a store past that extent
 * is a compile-time bounds error, same as libc calloc. */
int main(void) {
    int *p = (int *)calloc_s(1, sizeof(int));
    if (p == (int *)0)
        return 1;
    p[3] = 1; /* [CPLUS-BOUNDS] index exceeds the 4-byte heap allocation */
    free_s(p);
    return 0;
}
