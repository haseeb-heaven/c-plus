#include "cplus/cplus.h"
#include <stdio.h>

/* P1.6 managed-memory lowering audit (runtime failure): a double release that
 * the static analysis cannot prove (the release goes through a function
 * pointer, so the aliasing is opaque) must still be caught at RUN time by the
 * managed-memory side table, not silently corrupt the heap. */
static void (*release_fn)(void *) = cplus_release;

int main(int argc, char **argv) {
    (void)argv;
    int *p = cplus_alloc(16);
    if (!p)
        return 1;
    if (argc > 99) {           /* opaque path so p is not "always" freed twice */
        cplus_release(p);
        return 0;
    }
    release_fn(p);
    release_fn(p);             /* second release: runtime must trap */
    printf("unreachable\n");
    return 0;
}
