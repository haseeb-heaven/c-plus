#include <stdlib.h>
#include <stdio.h>
int main(void) {
    int *p = malloc(sizeof(int));
    *p = 7;
    int v = *p;
    free(p);
    printf("%d\n", v);
    return 0;
}
