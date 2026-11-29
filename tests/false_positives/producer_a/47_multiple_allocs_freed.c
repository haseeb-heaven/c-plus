#include <stdlib.h>
/* SAFE: three distinct allocations are each released once, no aliasing. */
int three(void) {
    int *a = malloc(sizeof(*a));
    int *b = malloc(sizeof(*b));
    int *c = malloc(sizeof(*c));
    if (a == NULL || b == NULL || c == NULL) {
        free(a); free(b); free(c); return 0;
    }
    *a = 1; *b = 2; *c = 3;
    int v = *a + *b + *c;
    free(a); free(b); free(c);
    return v;
}

int main(void) { return 0; }
