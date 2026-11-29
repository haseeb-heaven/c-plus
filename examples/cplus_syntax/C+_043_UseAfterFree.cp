/* C+_043_UseAfterFree.cp - SAFETY DIAGNOSTIC: use-after-free rejection under
 * --default. Dereferencing a released owner is rejected with
 * [CPLUS-LIFETIME]; the compiler tracks the release and the later access.
 * CHECK-ONLY: this snippet is fed to 'c+ check', never linked.
 *
 *   c+ check --default examples/cplus_syntax/C+_043_UseAfterFree.cp
 */
#include <stdlib.h>
#include "cplus/cplus.h"

int main(void) {
    int *allocated_value = (int *)malloc(sizeof(int));
    *allocated_value = 7;
    free(allocated_value);
    *allocated_value = 9;
    return 0;
}
