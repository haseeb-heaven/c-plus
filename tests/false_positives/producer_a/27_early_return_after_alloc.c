#include <stdlib.h>
/* SAFE: ownership is transferred to the callee via out parameter before the
   early return, and the caller frees the block; no live pointer is dropped. */
static void publish(int *slot, int **out) { *slot = 8; *out = slot; }
int make_value(void) {
    int *p = malloc(sizeof(*p));
    int *out = NULL;
    if (p == NULL) return 0;
    publish(p, &out);
    if (out == NULL) { free(p); return 0; }
    free(out);
    return 1;
}

int main(void) { return 0; }
