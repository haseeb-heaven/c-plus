/* C+_016_NestedDatastack.cp - ADVANCED: nested datastack scratch scopes with
 * automatic rewind at each scope exit (16 bytes per int slot).
 * Build: c+ <file> --default --sanitize=none -o /tmp/syn
 * Expected stdout (exact):
 *   outer used 16
 *   inner used 32
 *   after inner 16
 *   after outer 0
 */
#include "cplus/cplus.h"
#include "stdlib/error.hp"
#include "stdlib/datastack.hp"

__thread stdlib_datastack stdlib_tls_datastack;

int main(void) {
    error status = error();
    stdlib_datastack *scratch_stack = stdlib_thread_datastack(&status);
    size_t base_used = (size_t)(scratch_stack->top - scratch_stack->base);
    size_t used_now;

    {
        stdlib_scratch_scope outer_scope = stdlib_scratch_scope(scratch_stack);
        int *outer_slot = (int *)stdlib_datastack_alloc(
            scratch_stack, sizeof(int), 4u, &status);
        *outer_slot = 11;
        used_now = (size_t)(scratch_stack->top - scratch_stack->base);
        println("outer used", used_now - base_used);

        {
            stdlib_scratch_scope inner_scope = stdlib_scratch_scope(scratch_stack);
            int *inner_slot = (int *)stdlib_datastack_alloc(
                scratch_stack, sizeof(int), 4u, &status);
            *inner_slot = 22;
            used_now = (size_t)(scratch_stack->top - scratch_stack->base);
            println("inner used", used_now - base_used);
        }

        used_now = (size_t)(scratch_stack->top - scratch_stack->base);
        println("after inner", used_now - base_used);
    }

    used_now = (size_t)(scratch_stack->top - scratch_stack->base);
    println("after outer", used_now - base_used);
    return 0;
}
