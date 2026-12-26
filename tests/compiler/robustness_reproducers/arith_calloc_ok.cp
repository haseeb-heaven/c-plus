#include <stdio.h>
#include <stdlib.h>
int main(int argc, char **argv) {
    (void)argv;
    int *p = calloc((size_t)argc, sizeof(int));
    p[0] = 7;
    printf("%d\n", p[0]);
    free(p);
    return 0;
}
