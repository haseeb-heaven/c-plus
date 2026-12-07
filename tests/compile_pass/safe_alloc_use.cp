#include "stdlib/safe/safe_c.h"

/* Correct public-API usage: allocate with malloc_s, use, then free_s exactly
 * once.  This must compile cleanly (no spurious use-after-free / double-free)
 * so the `_s` release tracking does not create false positives. */
int main(void) {
    int *item = (int *)malloc_s(sizeof(int));
    if (item == (int *)0)
        return 1;
    *item = 7;
    int value = *item;
    free_s(item);
    return value == 7 ? 0 : 1;
}
