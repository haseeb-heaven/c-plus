/* spec: CTL-5, DIV -- a braced defer block is accepted but is not deferred:
 * it runs immediately and again at scope exit (issue #339). Recorded, not
 * required to pass. */
#include <stdio.h>

int main(void) {
    printf("start\n");
    defer { printf("deferred\n"); }
    printf("body\n");
    return 0;
}
