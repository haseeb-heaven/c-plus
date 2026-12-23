/* The free happens in free_helper.c, the use here: a cross-TU use-after-free. */
#include <stdlib.h>

void free_it(void *p);

int main(void) {
    int *p = malloc(sizeof(int));
    *p = 42;
    free_it(p);
    return *p;
}
