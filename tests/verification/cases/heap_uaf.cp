/* Deliberately unsound: a released allocation is written again.
 * In safe mode the C+ front end refuses to lower this program at all, so the
 * manifest checks that rejection; in legacy C mode the program is lowered and
 * the backend has to catch the use-after-free on its own. */
#include <assert.h>
#include <stdlib.h>

extern int __VERIFIER_nondet_int(void);

int main(void) {
    int *p = (int *)malloc(4 * sizeof(int));
    p[0] = 1;
    free(p);
    if (__VERIFIER_nondet_int()) p[0] = 2;
    return 0;
}
