#include <stdlib.h>
/* SAFE: the original pointer is only replaced after a successful realloc. */
int resize(size_t n) {
    int *p = malloc(sizeof(*p));
    if (p == NULL) return 0;
    *p = 5;
    int *tmp = realloc(p, n * sizeof(*p));
    if (tmp == NULL) { free(p); return 0; }
    free(tmp);
    return 1;
}

int main(void) { return 0; }
