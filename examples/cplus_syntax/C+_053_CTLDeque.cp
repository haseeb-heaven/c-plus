/* C+ syntax 053: vendored CTL deque rolling window behind a C ABI shim.  The
 * window size is a DataStack slot; a C+ class owns the handle and drop()
 * releases it once at scope exit.
 * Build: c+ <file> --default --sanitize=none -I. -Ithird_party/ctl shim.o
 * Expected stdout (exact):
 *   DEQUE size 3 first 2 last 4
 *   DEQUE sum 9
 *   DEQUE dropped 1
 */
#include "cplus/cplus.h"
#include "stdlib/datastack.hp"
#include "stdlib/scoped_mem.hp"
#include "examples/cplus_syntax/ctl_datastack_shim.h"

class CtlDeque {
    void *handle;
    size_t keep;
    int released;

    CtlDeque(size_t window_size) {
        this->handle = ctl_noheap_deq_create();
        this->keep = window_size;
        this->released = 0;
    }

    void add(int incoming_value) {
        ctl_noheap_deq_push(this->handle, incoming_value);
        while (ctl_noheap_deq_size(this->handle) > this->keep)
            ctl_noheap_deq_pop_front(this->handle);
    }

    size_t size(void) {
        return ctl_noheap_deq_size(this->handle);
    }

    int value_at(size_t index) {
        return ctl_noheap_deq_at(this->handle, index);
    }

    void drop(void) {
        if (this->released)
            return;
        this->released = 1;
        ctl_noheap_deq_destroy(this->handle);
        println("DEQUE dropped", 1);
    }
};

int main(void) {
    error allocation_error = error();
    stdlib_datastack *datastack = stdlib_thread_datastack(&allocation_error);
    if (datastack == (stdlib_datastack *)0)
        return 1;
    stdlib_scratch_scope reclaim_scope = stdlib_scratch_scope(datastack);
    size_t *window_setting =
        (size_t *)stdlib_datastack_alloc(datastack, sizeof(size_t), 1u, &allocation_error);
    if (window_setting == (size_t *)0)
        return 2;
    *window_setting = 3;
    CtlDeque recent = CtlDeque(*window_setting);
    int incoming_values[4] = {100, 2, 3, 4};
    for (size_t index = 0; index < 4; index++)
        recent.add(incoming_values[index]);
    int total = 0;
    size_t item_index = 0;
    while (item_index < recent.size()) {
        total += recent.value_at(item_index);
        item_index++;
    }
    println("DEQUE size", recent.size(), "first", recent.value_at(0), "last",
            recent.value_at(recent.size() - 1));
    println("DEQUE sum", total);
    return 0;
}
