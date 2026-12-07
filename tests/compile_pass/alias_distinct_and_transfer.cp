#include <stdlib.h>
#include "cplus/cplus.h"

/* P0.2 compile-pass: legitimate patterns that must NOT be flagged as mutable
 * aliasing.
 *
 *  1. Two DISTINCT owners passed to a helper that writes through each is fine.
 *  2. An explicit ownership-transfer call (dst, src) is valid aliasing: the
 *     callee performs its own alias/validity handling.
 */
static void fill(int *a, int *b) {
    *a = 1;
    *b = 2;
}

/* Minimal stand-in for the stdlib ownership-transfer contract. */
static int move_owner(void **dst, void **src) {
    if (!dst || !src || *src == (void *)0)
        return -1;
    *dst = *src;
    *src = (void *)0;
    return 0;
}

int main(void) {
    int *p = (int *)malloc(sizeof(int));
    int *r = (int *)malloc(sizeof(int));
    if (!p || !r) {
        free(p);
        free(r);
        return 1;
    }
    fill(p, r);              /* distinct owners: valid */
    void * CPLUS_NULLABLE dst = (void * CPLUS_NULLABLE)0;
    void *src = (void *)p;   /* ownership transfer: valid aliasing */
    if (move_owner(&dst, &src) != 0) {
        free(p);
        free(r);
        return 2;
    }
    free(dst);
    free(r);
    return 0;
}
