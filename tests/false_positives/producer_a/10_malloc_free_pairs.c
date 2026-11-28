#include <stdlib.h>
/* SAFE: each allocation has exactly one matching free on the same pointer. */
int two_values(void) {
    int *a = malloc(sizeof(*a));
    int *b = malloc(sizeof(*b));
    if (a == NULL || b == NULL) { free(a); free(b); return 1; }
    *a = 1; *b = 2;
    int v = *a + *b;
    free(a);
    free(b);
    return v;
}

int main(void) { return 0; }
