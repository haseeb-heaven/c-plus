#include <stdlib.h>
/* SAFE: the inner block's pointer is confined to that block and freed there. */
int nested(void) {
    int outer = 1;
    {
        int *inner = malloc(sizeof(*inner));
        if (inner == NULL) return outer;
        *inner = 2;
        outer += *inner;
        free(inner);
    }
    return outer;
}

int main(void) { return 0; }
