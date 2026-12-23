/* In-bounds pointer formation on a heap array: `p + i` goes through
 * cplus_check_bounds/cplus_check_ptr_formation, which the verification model
 * in tests/verification/model/ does not cover yet.
 * Expected: UNSUPPORTED, never a pass.  This row exists to keep the suite
 * honest about what it can and cannot represent. */
#include <assert.h>
#include <stdlib.h>

int main(void) {
    int *p = (int *)malloc(8 * sizeof(int));
    int *q = p + 3;
    *q = 7;
    assert(p[3] == 7);
    free(p);
    return 0;
}
