#include <stddef.h>
/* SAFE: i starts at 0, increments by 1, and stops strictly before n. */
int accumulate(const int *a, size_t n) {
    int sum = 0;
    for (size_t i = 0; i < n; ++i) sum += a[i];
    return sum;
}

int main(void) { return 0; }
