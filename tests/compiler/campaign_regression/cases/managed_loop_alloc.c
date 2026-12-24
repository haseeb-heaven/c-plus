/* Managed allocation declared inside a loop body is RAII-cleaned per
 * iteration; it must not be reported as an overwritten allocation leak. */
#include <stdio.h>
#include "cplus/cplus.h"
int main(void) {
    int total = 0;
    for (int i = 0; i < 3; i++) {
        managed int *p = cplus_new(int);
        *p = i + 1;
        total += *p;
    }
    printf("total=%d\n", total);
    return 0;
}
