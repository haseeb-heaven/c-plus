/* spec: OWN-7 -- reallocating into the binding that is its own source is
   rejected. */
#include <stdio.h>
#include <stdlib.h>

int main(void) {
    int *p = malloc(sizeof(int) * 2);
    p[0] = 1;
    p = realloc(p, sizeof(int) * 4);
    printf("%d\n", p[0]);
    free(p);
    return 0;
}
