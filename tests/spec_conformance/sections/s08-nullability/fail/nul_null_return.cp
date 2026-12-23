/* spec: NULL-1 -- a null constant may not be returned from a function that
 * returns a pointer. */
#include <stdio.h>

static int *none(void) { return 0; }

int main(void) {
    int *p = none();
    printf("%d\n", p == 0);
    return 0;
}
