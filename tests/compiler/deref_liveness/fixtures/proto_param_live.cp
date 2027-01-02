/* Negative control for proto_param: the same prototype shape with the
 * pointer still live must print the live value. */
#include <stdio.h>
#include "cplus/cplus.h"

static int read_it(int *p);

static int read_it(int *p) {
    return *p;
}

int main(void) {
    int *p = (int *)cplus_alloc(sizeof(int));
    if (p == NULL) {
        return 1;
    }
    *p = 55;
    int v = read_it(p);
    printf("proto_live=%d\n", v);
    cplus_release(p);
    return 0;
}
