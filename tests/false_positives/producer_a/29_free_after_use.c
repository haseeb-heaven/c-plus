#include <stdlib.h>
/* SAFE: the block is used only before free and is never touched afterwards. */
int value_then_free(void) {
    int *p = malloc(sizeof(*p));
    if (p == NULL) return 0;
    *p = 13;
    int v = *p;
    free(p);
    return v;
}

int main(void) { return 0; }
