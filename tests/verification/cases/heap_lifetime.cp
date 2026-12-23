/* Heap lifetime, safe: every allocated byte is written, read and released.
 * Expected: no violation within the bound, with malloc assumed to succeed. */
#include <assert.h>
#include <stdlib.h>

int main(void) {
    int *p = (int *)malloc(4 * sizeof(int));
    for (int i = 0; i < 4; i++) p[i] = i * 2;
    assert(p[3] == 6);
    free(p);
    return 0;
}
