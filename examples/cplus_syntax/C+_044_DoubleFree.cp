/* C+_044_DoubleFree.cp - SAFETY DIAGNOSTIC: double-free rejection under
 * --default. Releasing the same owner twice is rejected with [CPLUS-OWNER];
 * ownership must be transferred instead of duplicated.
 * CHECK-ONLY: this snippet is fed to 'c+ check', never linked.
 *
 *   c+ check --default examples/cplus_syntax/C+_044_DoubleFree.cp
 */
#include <stdlib.h>
#include "cplus/cplus.h"

int main(void) {
    int *allocated_value = (int *)malloc(sizeof(int));
    free(allocated_value);
    free(allocated_value);
    return 0;
}
