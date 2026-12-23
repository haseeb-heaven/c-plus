/* Safe array access: constant bounds, no dynamic index.
 * Expected: the independent backend finds no violation within its bound. */
#include <assert.h>

static int square_sum(const int *values, int count) {
    int total = 0;
    for (int i = 0; i < count; i++) total += values[i] * values[i];
    return total;
}

int main(void) {
    int a[4];
    for (int i = 0; i < 4; i++) a[i] = i;
    assert(square_sum(a, 4) == 14);
    return 0;
}
