#include <stddef.h>
/* SAFE: the callee only reads a borrowed pointer and performs no release. */
static int read_only(const int *p, size_t n) {
    int sum = 0;
    for (size_t i = 0; i < n; ++i) sum += p[i];
    return sum;
}
int caller_borrow(void) { int a[2] = {1,2}; return read_only(a, 2); }

int main(void) { return 0; }
