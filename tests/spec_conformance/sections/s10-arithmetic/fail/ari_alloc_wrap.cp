/* spec: ARI-4 -- an allocation whose byte extent wraps size_t is rejected. */
#include <stdio.h>
#include "cplus/cplus.h"

int main(void) {
    size_t count = 4611686018427387904ull;
    int *block = (int *)cplus_alloc(sizeof(int) * count);
    printf("%p\n", (void *)block);
    return 0;
}
