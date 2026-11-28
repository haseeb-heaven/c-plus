#include <stddef.h>
/* SAFE: p advances at most to one-past-the-end and is never dereferenced there. */
int scan(const int *a, size_t n) {
    const int *p = a;
    const int *end = a + n;
    int sum = 0;
    while (p < end) { sum += *p; ++p; }
    return sum;
}

int main(void) { return 0; }
