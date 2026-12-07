#include <stdlib.h>

/* Regression: a standalone `realloc(p, n);` (result discarded) that happens to
 * follow an unrelated assignment must still be reported -- the earlier
 * assignment is not realloc's target, so the result is genuinely unhandled. */
int main(void) {
    unsigned char *p = (unsigned char *)malloc(8);
    if (!p)
        return 1;
    int unrelated = 0;
    unrelated = 5;            /* unrelated assignment, not realloc's target */
    (void)realloc(p, 16);     /* [CPLUS-ALIAS] result discarded */
    free(p);
    return unrelated == 5 ? 0 : 1;
}
