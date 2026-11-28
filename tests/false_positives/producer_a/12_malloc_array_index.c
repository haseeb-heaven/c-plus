#include <stdlib.h>
/* SAFE: the loop index is strictly less than the allocated element count n. */
void fill(size_t n, int value) {
    int *p = malloc(n * sizeof(*p));
    if (p == NULL) return;
    for (size_t i = 0; i < n; ++i) p[i] = value;
    free(p);
}

int main(void) { return 0; }
