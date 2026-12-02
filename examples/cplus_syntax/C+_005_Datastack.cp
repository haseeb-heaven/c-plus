/* C+ syntax 005: datastack scratch scopes - no-heap style.
 * Expected output:
 *   scratch 7
 *   used 16
 *   after drop 0
 */
#include "cplus/cplus.h"
#include "stdlib/error.hp"
#include "stdlib/datastack.hp"

/* Standalone sample: the small runtime does not supply this TLS definition. */
__thread stdlib_datastack stdlib_tls_datastack;

int main(void) {
    error e = error();
    stdlib_datastack *ds = stdlib_thread_datastack(&e);
    if (ds == (stdlib_datastack *)0) {
        println("no datastack");
        return 1;
    }
    size_t base = (size_t)(ds->top - ds->base);
    {
        stdlib_scratch_scope scope = stdlib_scratch_scope(ds);
        int *p = (int *)stdlib_datastack_alloc(ds, sizeof(int), 4u, &e);
        if (p == (int *)0) {
            println("alloc refused");
            return 2;
        }
        *p = 7;
        println("scratch", *p);
        println("used", (size_t)(ds->top - ds->base) - base);
        scope.drop(); /* one store restores the top */
        println("after drop", (size_t)(ds->top - ds->base) - base);
    }
    return 0; /* no malloc/free, no per-object drop */
}
