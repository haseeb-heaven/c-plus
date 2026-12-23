/* spec: CTL-2 -- a defer belongs to the iteration that declared it. */
#include <stdio.h>

int main(void) {
    for (int i = 0; i < 2; i++) {
        defer printf("defer %d\n", i);
        printf("work %d\n", i);
    }
    printf("end\n");
    return 0;
}
