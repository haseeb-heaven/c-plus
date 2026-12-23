/* spec: DEC-5 -- default arguments are filled at the C+ call site. */
#include <stdio.h>

static int add(int a, int b = 2) { return a + b; }

int main(void) {
    printf("%d %d\n", add(1), add(1, 5));
    return 0;
}
