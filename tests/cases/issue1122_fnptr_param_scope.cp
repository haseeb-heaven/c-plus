#include <stdio.h>

/* issue #1122: a parameter declared inside a function-pointer prototype
 * declarator is scoped to that declarator and must not hijack deduction of
 * the global `double v` later in the translation unit. */
template <typename T> T twice(T x) { return x + x; }
double v = 1.5;
void reg(int (*fp)(char v));
double use(void) { return twice(v); }
int main(void) {
    printf("%.1f\n", use());
    return 0;
}
