#include <stdio.h>

/* issue #1121: a conditional-expression template argument deduces the
 * usual-arithmetic-conversion type of the two branches, not the type of the
 * first token. */
template <typename T> int size_of_arg(T x) { return (int)sizeof(x); }
template <typename T> T twice(T x) { return x + x; }
int main(void) {
    int c = 0;
    printf("%d\n", size_of_arg(c ? 1 : 2L));
    printf("%.1f\n", twice(c ? 1 : 2.5));
    return 0;
}
