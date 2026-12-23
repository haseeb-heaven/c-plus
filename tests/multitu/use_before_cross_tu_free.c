/* Control: using the pointer before the cross-TU free is valid and must keep
 * compiling. */
#include <stdio.h>
#include <stdlib.h>

void free_it(void *p);

int main(void) {
    int *p = malloc(sizeof(int));
    *p = 42;
    printf("%d\n", *p);
    free_it(p);
    return 0;
}
