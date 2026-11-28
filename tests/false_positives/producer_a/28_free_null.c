#include <stdlib.h>
/* SAFE: C guarantees free(NULL) is a no-op, so no check is required. */
void release_null(void) {
    int *p = NULL;
    free(p);
    free(NULL);
}

int main(void) { return 0; }
