#include "stdlib/safe/safe_c.h"

/* Public code allocates through malloc_s; its result must carry the same
 * provable heap extent as libc malloc, so an out-of-bounds store is a
 * compile-time bounds error. */
int main(void) {
    int *p = (int *)malloc_s(sizeof(int));
    if (p == (int *)0)
        return 1;
    p[3] = 1; /* [CPLUS-BOUNDS] index exceeds the 4-byte heap allocation */
    free_s(p);
    return 0;
}
