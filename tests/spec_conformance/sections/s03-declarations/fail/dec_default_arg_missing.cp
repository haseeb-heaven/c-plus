/* spec: DEC-5 -- a call that omits a parameter with no default is rejected. */
#include <stdio.h>

static int g(int a, int b = 2) { return a + b; }

int main(void) {
    printf("%d\n", g());
    return 0;
}
