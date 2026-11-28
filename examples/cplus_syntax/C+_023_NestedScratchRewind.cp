/* C+ syntax 023: nested scratch marks with explicit rewind at each leave.
 * Build: c+ <file> --default --sanitize=none -o /tmp/syn
 * Expected stdout (exact):
 *   REWIND outer=32 inner=64 after_inner=32 after_outer=0 sum=1931
 */
#include <stdio.h>
#include "cplus/cplus.h"
#include "stdlib/error.hp"
#include "stdlib/datastack.hp"

__thread stdlib_datastack stdlib_tls_datastack;

static size_t used_bytes(const stdlib_datastack *stack, size_t base_used) {
    return (size_t)(stack->top - stack->base) - base_used;
}

int main(void) {
    error status = error();
    stdlib_datastack *scratch = stdlib_thread_datastack(&status);
    size_t base_used = (size_t)(scratch->top - scratch->base);
    size_t after_inner = 0;
    size_t after_outer = 0;
    int checksum = 0;

    stdlib_scratch_mark outer_mark = stdlib_scratch_enter(scratch);
    int *outer_values = (int *)stdlib_datastack_alloc(
        scratch, sizeof(int) * 5u, 4u, &status);
    for (auto index = 0; index < 5; index++) {
        outer_values[index] = 100 + (int)index;
    }
    size_t outer_used = used_bytes(scratch, base_used);

    stdlib_scratch_mark inner_mark = stdlib_scratch_enter(scratch);
    int *inner_values = (int *)stdlib_datastack_alloc(
        scratch, sizeof(int) * 7u, 4u, &status);
    for (auto index = 0; index < 7; index++) {
        inner_values[index] = 200 + (int)index;
    }
    size_t inner_used = used_bytes(scratch, base_used);
    for (auto index = 0; index < 5; index++) checksum += outer_values[index];
    for (auto index = 0; index < 7; index++) checksum += inner_values[index];

    stdlib_scratch_leave(scratch, inner_mark);
    after_inner = used_bytes(scratch, base_used);
    stdlib_scratch_leave(scratch, outer_mark);
    after_outer = used_bytes(scratch, base_used);

    printf("REWIND outer=%zu inner=%zu after_inner=%zu after_outer=%zu sum=%d\n",
           outer_used, inner_used, after_inner, after_outer, checksum);
    return 0;
}
