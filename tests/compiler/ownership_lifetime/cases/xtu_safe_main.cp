#include <stdlib.h>
#include <stdio.h>
void release_it(void *p);
int main(void) {
    int *p = malloc(sizeof(int));
    *p = 42;
    int v = *p;
    release_it(p);
    printf("%d\n", v);
    return 0;
}
