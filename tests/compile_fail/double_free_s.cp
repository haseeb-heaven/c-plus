#include "stdlib/safe/safe_c.h"

/* Releasing the same safe-managed pointer twice is a double free; the
 * compiler must reject it for free_s() just as it does for free(). */
int main(void) {
    int *item = (int *)malloc_s(sizeof(int));
    if (item == (int *)0)
        return 1;
    free_s(item);
    free_s(item); /* double free refused */
    return 0;
}
