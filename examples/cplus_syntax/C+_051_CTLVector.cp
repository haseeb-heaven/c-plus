/* C+ syntax 051: vendored CTL vector behind a C ABI shim; a C+ class owns the
 * handle, drop() releases once, checked_at() wraps the checked API.  CTL bytes
 * are DataStack bumps reclaimed by one scope rewind.
 * Build: c+ <file> --default --sanitize=none -I. -Ithird_party/ctl shim.o
 * Expected stdout (exact):
 *   VECTOR size 3 first 10 middle 20 last 30
 *   CHECKED index_3 missing
 *   VECTOR dropped 1
 */
#include "cplus/cplus.h"
#include "stdlib/datastack.hp"
#include "stdlib/scoped_mem.hp"
#include "examples/cplus_syntax/ctl_datastack_shim.h"

class CtlVector {
    void *handle;
    int released;

    CtlVector(void) {
        this->handle = ctl_noheap_vec_create();
        this->released = 0;
    }

    void append(int incoming_value) {
        ctl_noheap_vec_push(this->handle, incoming_value);
    }

    int checked_at(size_t index, int *out_value) {
        if (index >= ctl_noheap_vec_size(this->handle))
            return -1;
        *out_value = ctl_noheap_vec_at(this->handle, index);
        return 0;
    }

    size_t size(void) {
        return ctl_noheap_vec_size(this->handle);
    }

    void drop(void) {
        if (this->released)
            return;
        this->released = 1;
        ctl_noheap_vec_destroy(this->handle);
        println("VECTOR dropped", 1);
    }
};

int main(void) {
    error allocation_error = error();
    stdlib_datastack *datastack = stdlib_thread_datastack(&allocation_error);
    if (datastack == (stdlib_datastack *)0)
        return 1;
    stdlib_scratch_scope reclaim_scope = stdlib_scratch_scope(datastack);
    CtlVector numbers = CtlVector();
    numbers.append(10);
    numbers.append(20);
    numbers.append(30);
    int first_value = 0, middle_value = 0, last_value = 0;
    int missing_value = 0;
    numbers.checked_at(0, &first_value);
    numbers.checked_at(1, &middle_value);
    numbers.checked_at(numbers.size() - 1, &last_value);
    int missing_status = numbers.checked_at(3, &missing_value);
    println("VECTOR size", numbers.size(), "first", first_value, "middle", middle_value, "last",
            last_value);
    if (missing_status != 0)
        println("CHECKED index_3 missing");
    return 0;
}
