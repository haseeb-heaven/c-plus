#include <stdlib.h>
/* SAFE: ownership is transferred to the caller, which frees the block once. */
static int *make(void) {
    int *p = malloc(sizeof(*p));
    if (p != NULL) *p = 17;
    return p;
}
int caller(void) {
    int *p = make();
    if (p == NULL) return 0;
    int v = *p;
    free(p);
    return v;
}

int main(void) { return 0; }
