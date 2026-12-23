/* spec: NULL-3 -- CPLUS_NULLABLE marks a pointer nullable and allows the null
 * initializer. */
#include <stdio.h>
#include "cplus/cplus.h"

int main(void) {
    CPLUS_NULLABLE int *p = 0;
    if (p != 0)
        printf("value %d\n", *p);
    printf("guarded\n");
    return 0;
}
