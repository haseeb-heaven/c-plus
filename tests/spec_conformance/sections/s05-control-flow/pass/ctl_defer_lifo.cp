/* spec: CTL-2 -- several defers run in reverse order at scope exit. */
#include <stdio.h>

int main(void) {
    printf("start\n");
    defer printf("first\n");
    defer printf("second\n");
    printf("body\n");
    return 0;
}
