#include <stdlib.h>

/* P0.3 regression: assigning realloc's result to a variable that already
 * aliases the old pointer is not the safe distinct-target pattern.  On success
 * realloc may move the block, leaving the other alias dangling. */
int main(void) {
    unsigned char *p = (unsigned char *)malloc(8);
    if (!p)
        return 1;

    unsigned char *q = p;             /* q aliases p */
    q = (unsigned char *)realloc(p, 16);
    free(q);
    return 0;
}
