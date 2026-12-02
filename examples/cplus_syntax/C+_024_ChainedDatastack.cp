/* C+ syntax 024: chained datastack blocks spill past the first bump chunk.
 * Build: c+ <file> --default --sanitize=none -o /tmp/syn
 * Expected stdout (exact):
 *   CHAIN spilled=1 live=1 stale=1 reused=1
 */
#include <stdio.h>
#include "cplus/cplus.h"
#include "stdlib/scoped_mem.hp"

int main(void) {
    error status = error();
    stdlib_datastack_chained chain;
    unsigned char *first_block = (unsigned char *)0;
    unsigned char *second_block = (unsigned char *)0;
    unsigned char *third_block = (unsigned char *)0;
    int spilled = 0;
    int live_before = 0;
    int stale_after = 0;
    int reused = 0;

    if (stdlib_datastack_chained_init(&chain, 256u, &status) != STDLIB_OK)
        return 2;
    {
        stdlib_datastack_chained_scope frame = stdlib_datastack_chained_scope(&chain);
        first_block = (unsigned char *)stdlib_datastack_chained_alloc(&chain, 128u, 16u, &status);
        second_block = (unsigned char *)stdlib_datastack_chained_alloc(&chain, 512u, 16u, &status);
        third_block = (unsigned char *)stdlib_datastack_chained_alloc(&chain, 512u, 16u, &status);
        spilled = stdlib_datastack_chained_blocks(&chain) >= 3u;
        live_before = stdlib_datastack_chained_is_live(&chain, first_block) &&
                      stdlib_datastack_chained_is_live(&chain, second_block) &&
                      stdlib_datastack_chained_is_live(&chain, third_block);
        frame.drop();
        stale_after = !stdlib_datastack_chained_is_live(&chain, first_block) &&
                      !stdlib_datastack_chained_is_live(&chain, second_block) &&
                      !stdlib_datastack_chained_is_live(&chain, third_block);
    }
    {
        stdlib_datastack_chained_scope frame = stdlib_datastack_chained_scope(&chain);
        unsigned char *again =
            (unsigned char *)stdlib_datastack_chained_alloc(&chain, 128u, 16u, &status);
        reused = again == first_block;
        frame.drop();
    }
    printf("CHAIN spilled=%d live=%d stale=%d reused=%d\n", spilled, live_before, stale_after,
           reused);
    stdlib_datastack_chained_destroy(&chain, &status);
    return 0;
}
