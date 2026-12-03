/* Issue 2: stdlib_realloc must honor allocation-failure injection and remain
 * failure-atomic.  The replacement allocation goes through the checked path. */
#include <stdio.h>
#include "cplus/cplus.h"
#include "stdlib/error.hp"

int main(void) {
    unsigned char *p;
    unsigned char *q;
    size_t old_size;
    unsigned long long old_gen;
    int failures = 0;

    stdlib_alloc_fail_reset();
    p = (unsigned char *)cplus_alloc(32u);
    if (p == (unsigned char *)0) { printf("FAIL alloc\n"); return 1; }
    if (!stdlib_meta_record(p, 32u, 1u)) { cplus_release(p); printf("FAIL record\n"); return 1; }
    p[0] = 0x5Au;
    old_size = stdlib_alloc_size(p);
    old_gen = stdlib_alloc_generation(p);
    if (old_size != 32u || old_gen == 0u) { cplus_release(p); printf("FAIL meta\n"); return 1; }

    /* Next allocation attempt (realloc replacement) should be injected-fail. */
    stdlib_alloc_fail_at(1);
    q = (unsigned char *)stdlib_realloc(p, 64u);
    if (q != (unsigned char *)0) ++failures;
    if (stdlib_alloc_size(p) != old_size) ++failures;
    if (stdlib_alloc_generation(p) != old_gen) ++failures;
    if (p[0] != 0x5Au) ++failures;

    stdlib_alloc_fail_reset();
    q = (unsigned char *)stdlib_realloc(p, 64u);
    if (q == (unsigned char *)0) ++failures;
    if (stdlib_alloc_size(q) != 64u) ++failures;
    if (q[0] != 0x5Au) ++failures;

    stdlib_release(q);
    stdlib_alloc_fail_reset();
    printf("%s\n", failures == 0 ? "REALLOC_INJECTION_OK" : "REALLOC_INJECTION_BAD");
    return failures == 0 ? 0 : 1;
}
