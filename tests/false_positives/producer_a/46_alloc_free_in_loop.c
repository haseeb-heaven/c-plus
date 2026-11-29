#include <stdlib.h>
/* SAFE: every iteration frees the block it allocated before the next one. */
void churn(size_t n) {
    for (size_t i = 0; i < n; ++i) {
        int *p = malloc(sizeof(*p));
        if (p == NULL) return;
        *p = (int)i;
        free(p);
    }
}

int main(void) { return 0; }
