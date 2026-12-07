#include <stdlib.h>

/* Regression: a null check written with a TYPEDEF cast null constant
 * (`p == (ipt)0`) must be recognised as a null guard, so the free() below is
 * not mistaken for an unreachable path and p is not reported as leaking on the
 * early return. */
typedef int *ipt;

int main(void) {
    int *p = (int *)malloc(32);
    if (p == (ipt)0)
        return 1;
    free(p);
    return 0;
}
