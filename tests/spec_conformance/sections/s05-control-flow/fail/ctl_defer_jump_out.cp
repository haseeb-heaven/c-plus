/* spec: CTL-4 -- a deferred statement may not jump out of its own cleanup. */
#include <stdio.h>

static int body(void) {
    defer return 5;
    return 1;
}

int main(void) {
    printf("%d\n", body());
    return 0;
}
