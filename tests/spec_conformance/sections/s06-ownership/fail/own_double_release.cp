/* spec: OWN-6 -- releasing the same binding twice is rejected. */
#include <stdio.h>
#include "cplus/cplus.h"

int main(void) {
    int *p = (int *)cplus_alloc(sizeof(int));
    cplus_release(p);
    cplus_release(p);
    return 0;
}
