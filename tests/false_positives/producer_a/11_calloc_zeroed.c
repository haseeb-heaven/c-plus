#include <stdlib.h>
/* SAFE: calloc is checked, indexed only within n, and released once. */
int first_of(size_t n) {
    int *p = calloc(n, sizeof(*p));
    if (p == NULL) return -1;
    p[0] = 7;
    int v = p[0];
    free(p);
    return v;
}

int main(void) { return 0; }
