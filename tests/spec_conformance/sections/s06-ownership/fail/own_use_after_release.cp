/* spec: OWN-6 -- dereferencing a released pointer is rejected. */
#include <stdio.h>
#include "cplus/cplus.h"

int main(void) {
    int *p = (int *)cplus_alloc(sizeof(int));
    cplus_release(p);
    *p = 5;
    printf("%d\n", *p);
    return 0;
}
