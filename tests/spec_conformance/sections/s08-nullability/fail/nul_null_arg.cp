/* spec: NULL-1 -- a null constant may not be passed to a pointer parameter. */
#include <stdio.h>

static void take(int *p) {
    if (p)
        printf("%d\n", *p);
}

int main(void) {
    take(0);
    return 0;
}
