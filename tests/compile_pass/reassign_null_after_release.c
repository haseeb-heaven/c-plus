/* Clearing a released handle and reusing the name for a fresh allocation. */
#include <stdlib.h>

int main(void) {
    int *p = (int *)malloc(sizeof(int));
    free(p);
    p = NULL;
    p = (int *)malloc(sizeof(int));
    free(p);
    return 0;
}
