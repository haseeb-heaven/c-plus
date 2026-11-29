#include <stdlib.h>
/* SAFE: the global pointer is checked and freed exactly once by its owner. */
static int *g_slot;
int use_global(void) {
    g_slot = malloc(sizeof(*g_slot));
    if (g_slot == NULL) return 0;
    *g_slot = 6;
    int v = *g_slot;
    free(g_slot);
    g_slot = NULL;
    return v;
}

int main(void) { return 0; }
