/* spec: DEC-3 -- auto takes the initializer's type; the initializer runs once. */
#include <stdio.h>

int main(void) {
    auto whole = 41;
    auto real = 1.5;
    auto ptr = &whole;
    printf("%d %.1f %d\n", whole, real, *ptr);
    return 0;
}
