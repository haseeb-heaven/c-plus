/* spec: DIA-4, BND-5 -- --legacy-c disables the bounds diagnostics: the same
 * subscript that s09-bounds/fail/bnd_constant_oob.cp rejects compiles here and
 * runs unchecked.  The array is static with a spare neighbour so the unchecked
 * write stays inside the object file instead of faulting; that the write is
 * unchecked is the claim, and nothing about the neighbour's contents is
 * asserted so the case does not depend on link order. */
#include <stdio.h>

static int values[4];
static int neighbour[4];

int main(void) {
    values[4] = 1;
    neighbour[0] = 0;
    printf("legacy ran\n");
    return 0;
}
