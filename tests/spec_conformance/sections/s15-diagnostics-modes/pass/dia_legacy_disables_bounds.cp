/* spec: DIA-4, BND-5 -- --legacy-c disables the bounds diagnostics: the same
 * subscript that s09-bounds/fail/bnd_constant_oob.cp rejects compiles here and
 * runs unchecked.  The array is static and has a spare neighbour so the
 * unchecked write does not fault; that the write is unchecked is the point. */
#include <stdio.h>

static int values[4];
static int neighbour[4];

int main(void) {
    values[4] = 1;
    printf("legacy ran %d\n", neighbour[0]);
    return 0;
}
