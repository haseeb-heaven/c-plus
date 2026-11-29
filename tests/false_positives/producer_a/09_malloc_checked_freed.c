#include <stdlib.h>
/* SAFE: a NULL check precedes every dereference and the block is freed once. */
int one_value(void) {
    int *p = malloc(sizeof(*p));
    if (p == NULL) return 1;
    *p = 42;
    int v = *p;
    free(p);
    return v;
}

int main(void) { return 0; }
