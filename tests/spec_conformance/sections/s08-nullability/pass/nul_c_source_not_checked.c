/* spec: NULL-5 -- the [CPLUS-NONNULL] check is scoped to .cp/.hp sources, so
 * the same program as plain C compiles. */
#include <stdio.h>

int main(void) {
    int *p = 0;
    printf("null %d\n", p == 0);
    return 0;
}
