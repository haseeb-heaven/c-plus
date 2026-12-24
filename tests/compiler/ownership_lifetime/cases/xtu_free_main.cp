#include <stdlib.h>
#include <stdio.h>
void free_it(void *p);
int main(void) {
    int *p = malloc(sizeof(int));
    *p = 42;
    free_it(p);
    printf("%d\n", *p);
    return 0;
}
