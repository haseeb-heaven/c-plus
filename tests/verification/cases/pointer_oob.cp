/* Pointer formation past the end of a heap array: cplus_check_ptr_formation
 * aborts for an offset outside [0, count].  (The companion pointer_arithmetic
 * case is the in-bounds direction.)
 * Expected: an Eva alarm at the modelled pointer-formation assertion. */
#include <stdlib.h>

int main(void) {
    int *p = (int *)malloc(8 * sizeof(int));
    if (!p) return 1;
    int *q = p + 9;
    (void)q;
    free(p);
    return 0;
}
