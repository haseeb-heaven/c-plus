/* spec: CTL-3 -- a defer runs on the return path, before the caller continues. */
#include <stdio.h>

static int body(void) {
    defer printf("cleanup\n");
    printf("body\n");
    return 7;
}

int main(void) {
    printf("value %d\n", body());
    return 0;
}
