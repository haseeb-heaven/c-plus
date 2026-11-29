/* C+ syntax 021: managed-heap allocation with an explicit cplus_release.
 * Build: c+ <file> --default --sanitize=none -o /tmp/syn
 * Expected stdout (exact):
 *   ALLOC bytes=4 value=41
 *   RELEASE live_restored=1
 */
#include <stdio.h>
#include "cplus/cplus.h"

int main(void) {
    size_t live_before = 0;
    size_t live_after = 0;
    int *owned_value;

    cplus_live_table_stats((size_t *)0, &live_before, (size_t *)0);
    owned_value = cplus_new(int);
    *owned_value = 41;
    printf("ALLOC bytes=%zu value=%d\n",
           cplus_alloc_bytes(owned_value), *owned_value);

    cplus_release(owned_value);   /* explicit release, no managed qualifier */
    cplus_live_table_stats((size_t *)0, &live_after, (size_t *)0);
    printf("RELEASE live_restored=%d\n", live_after == live_before);
    return 0;
}
