#include <stdlib.h>
/* SAFE: realloc(NULL, n) is defined as malloc(n); the result is checked and freed. */
int fresh(void) {
    int *tmp = realloc(NULL, 8u * sizeof(*tmp));
    if (tmp == NULL) return 0;
    tmp[0] = 3;
    free(tmp);
    return 1;
}

int main(void) { return 0; }
