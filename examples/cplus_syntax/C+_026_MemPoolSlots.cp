/* C+ syntax 026: fixed-size mem_pool slots with checked release and reuse.
 * Build: c+ <file> --default --sanitize=none -o /tmp/syn
 * Expected stdout (exact):
 *   POOL live=2 peak=2 reused=1 zeroed=1 double_free_refused=1
 */
#include <stdio.h>
#include "cplus/cplus.h"
#include "stdlib/mempool.hp"

int main(void) {
    error status = error();
    stdlib_mem_pool slots;
    int *first_slot;
    int *second_slot;
    int *reused_slot;
    size_t peak_slots = 0;
    size_t live_slots = 0;
    int reused = 0;
    int zeroed = 0;
    int double_free_refused = 0;

    if (stdlib_mem_pool_init(&slots, sizeof(int), 2u, &status) != STDLIB_OK)
        return 2;
    first_slot = (int *)stdlib_mem_pool_alloc(&slots, &status);
    second_slot = (int *)stdlib_mem_pool_alloc(&slots, &status);
    if (first_slot == (int *)0 || second_slot == (int *)0)
        return 3;
    *first_slot = 11;
    *second_slot = 22;
    peak_slots = slots.peak;

    stdlib_mem_pool_release(&slots, first_slot, &status);
    status.clear();
    stdlib_mem_pool_release(&slots, first_slot, &status);
    double_free_refused = status.failed_now();
    reused_slot = (int *)stdlib_mem_pool_alloc(&slots, &status);
    reused = reused_slot == first_slot;
    zeroed = *reused_slot == 0;
    live_slots = slots.live;

    printf("POOL live=%zu peak=%zu reused=%d zeroed=%d double_free_refused=%d\n", live_slots,
           peak_slots, reused, zeroed, double_free_refused);
    stdlib_mem_pool_destroy(&slots, &status);
    return 0;
}
