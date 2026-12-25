#include <stdio.h>
#include <stdlib.h>
static int f(int c) {
    int *p = malloc(sizeof(int));
    if (!p) return -1;
    *p = c ? 1 : 2;
    int v = *p;
    free(p);
    return v;
}
int main(void) {
    printf("%d\n", f(1));
    return 0;
}
