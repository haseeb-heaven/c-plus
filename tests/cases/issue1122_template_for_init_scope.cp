#include <stdio.h>

/* issue #1122: a `for`-init variable's scope ends with the loop statement, so
 * `twice(v)` after the loop deduces the global `double v`, not the loop's
 * shadowing `int v`. */
template <typename T> T twice(T x) { return x + x; }
double v = 1.5;
double use(void) {
    for (int v = 0; v < 1; v++) { }
    return twice(v);
}
int main(void) {
    printf("%.1f\n", use());
    return 0;
}
