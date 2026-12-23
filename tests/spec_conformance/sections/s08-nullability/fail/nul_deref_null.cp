/* spec: NULL-4 -- dereferencing a provably null pointer is rejected. */
#include <stdio.h>

int main(void) {
    int *p = nullptr;
    *p = 1;
    printf("%d\n", *p);
    return 0;
}
