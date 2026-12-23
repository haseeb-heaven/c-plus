/* spec: CTL-1, CTL-2, CTL-5 -- a braced defer block is a deferred region: it
 * runs once, after the rest of the scope (issue #339 fixed the earlier
 * double-execution). */
#include <stdio.h>

int main(void) {
    printf("start\n");
    defer {
        printf("deferred one\n");
        printf("deferred two\n");
    }
    printf("body\n");
    return 0;
}
