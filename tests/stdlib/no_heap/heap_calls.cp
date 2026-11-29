/* Negative: calloc/realloc/free (and aligned_alloc) are refused in the same
 * no-heap TU.  malloc is covered by bad.cp. */
#include <stdlib.h>
#include "stdlib/no_heap.hp"
int main(void) {
    void *p = calloc(2u, 16u);
    p = realloc(p, 64u);
    free(p);
    return 0;
}
