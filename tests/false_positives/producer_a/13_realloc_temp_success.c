#include <stdlib.h>
/* SAFE: realloc's result goes to a temp pointer; on failure the original is
   still owned and freed, on success the grown block is freed exactly once. */
int grow(int *p, size_t n) {
    int *tmp = realloc(p, n * sizeof(*p));
    if (tmp == NULL) { free(p); return 0; }
    p = tmp;
    p[0] = 1;
    free(p);
    return 1;
}

int main(void) { return 0; }
