/* C+ syntax 030: no-heap opt-in policy - user code uses scoped, arena and
 * pool memory only after macros forbid direct heap calls.
 * Build: c+ <file> --default --sanitize=none -o /tmp/syn
 * Expected stdout (exact):
 *   NOHEAP stack=1 sum=6
 *   NOHEAP arena=1 value=64
 *   NOHEAP pool=1 slot=5
 */
#include <stdio.h>
#include "cplus/cplus.h"
#include "stdlib/scoped_mem.hp"
#define CPLUS_NO_HEAP
#include "stdlib/no_heap.hp" /* policy macros must come last */

__thread stdlib_datastack stdlib_tls_datastack;

int main(void) {
    error status = error();
    stdlib_scoped_stack *scratch = stdlib_scoped_stack_current(&status);
    stdlib_dyn_arena region;
    stdlib_handle_pool handles;
    stdlib_pool_ref handle;

    {
        stdlib_scoped_scope frame = stdlib_scoped_scope(scratch);
        int *numbers = (int *)stdlib_scoped_alloc(scratch, sizeof(int) * 3u, &status);
        if (numbers != (int *)0) {
            numbers[0] = 1;
            numbers[1] = 2;
            numbers[2] = 3;
        }
        printf("NOHEAP stack=%d sum=%d\n", numbers != (int *)0,
               numbers == (int *)0 ? -1 : numbers[0] + numbers[1] + numbers[2]);
        frame.drop();
    }

    if (stdlib_dyn_arena_open(&region, 256u, &status) == STDLIB_OK) {
        int *arena_value = (int *)stdlib_dyn_arena_take(&region, sizeof(int), &status);
        if (arena_value != (int *)0)
            *arena_value = 64;
        printf("NOHEAP arena=%d value=%d\n", arena_value != (int *)0,
               arena_value == (int *)0 ? -1 : *arena_value);
        stdlib_dyn_arena_release(&region, arena_value, &status);
        stdlib_dyn_arena_rewind(&region, &status);
    }

    if (stdlib_handle_pool_open(&handles, sizeof(int), 4u, &status) == STDLIB_OK) {
        if (stdlib_handle_pool_take(&handles, &handle, &status) == STDLIB_OK) {
            int *slot_value = (int *)stdlib_pool_ref_get(&handle, &status);
            if (slot_value != (int *)0)
                *slot_value = 5;
            printf("NOHEAP pool=%d slot=%d\n", slot_value != (int *)0,
                   slot_value == (int *)0 ? -1 : *slot_value);
            stdlib_pool_ref_release(&handle, &status);
        }
        stdlib_slot_pool_destroy(&handles, &status);
    }
    return 0;
}
