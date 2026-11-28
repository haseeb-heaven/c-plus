#include <stdlib.h>
/* SAFE: comparator only reads its two live elements; array size is exact. */
static int cmp_int(const void *a, const void *b) {
    int x = *(const int *)a, y = *(const int *)b;
    return (x > y) - (x < y);
}
int sorted_first(void) {
    int v[4] = {4, 1, 3, 2};
    qsort(v, 4, sizeof v[0], cmp_int);
    return v[0];
}

int main(void) { return 0; }
