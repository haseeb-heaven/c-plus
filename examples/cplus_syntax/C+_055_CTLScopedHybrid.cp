/* C+ syntax 055: hybrid durable + scratch on one DataStack.  A CTL vector
 * lives below the scratch mark and survives; a scratch bonus above the mark
 * is reclaimed by one store when the inner scope drops.
 * Build: c+ <file> --default --sanitize=none -I. -Ithird_party/ctl shim.o
 * Expected stdout (exact):
 *   HYBRID scratch bonus 2 top_restored 1
 *   HYBRID durable 2 1 2
 *   HYBRID dropped 1
 */
#include "cplus/cplus.h"
#include "stdlib/datastack.hp"
#include "stdlib/scoped_mem.hp"
#include "examples/cplus_syntax/ctl_datastack_shim.h"

class CtlTally {
    void *handle;
    int released;

    CtlTally(void) {
        this->handle = ctl_noheap_vec_create();
        this->released = 0;
    }

    void record(int item) {
        ctl_noheap_vec_push(this->handle, item);
    }

    size_t size(void) {
        return ctl_noheap_vec_size(this->handle);
    }

    int at(size_t index) {
        return ctl_noheap_vec_at(this->handle, index);
    }

    void drop(void) {
        if (this->released)
            return;
        this->released = 1;
        ctl_noheap_vec_destroy(this->handle);
        println("HYBRID dropped", 1);
    }
};

int main(void) {
    error allocation_error = error();
    stdlib_datastack *datastack = stdlib_thread_datastack(&allocation_error);
    if (datastack == (stdlib_datastack *)0)
        return 1;
    CtlTally tally = CtlTally();
    tally.record(2);
    tally.record(1);
    tally.record(2);
    size_t durable_top = (size_t)((*datastack).top - (*datastack).base);
    int bonus = 0, top_restored = 0;
    {
        stdlib_scratch_scope scratch_scope = stdlib_scratch_scope(datastack);
        int *scratch_bonus =
            (int *)stdlib_datastack_alloc(datastack, sizeof(int), 1u, &allocation_error);
        if (scratch_bonus == (int *)0)
            return 2;
        *scratch_bonus = 0;
        size_t index = 0;
        while (index < tally.size()) {
            if (tally.at(index) == 2)
                (*scratch_bonus)++;
            index++;
        }
        bonus = *scratch_bonus;
    }
    top_restored = (size_t)((*datastack).top - (*datastack).base) == durable_top ? 1 : 0;
    println("HYBRID scratch bonus", bonus, "top_restored", top_restored);
    println("HYBRID durable", tally.at(0), tally.at(1), tally.at(2));
    return 0;
}
