/* C+ syntax 054: vendored CTL map behind a C ABI shim; a C+ class owns it,
 * drop() releases it once, and checked_get() reports a missing key by status.
 * All map nodes are DataStack bumps, reclaimed by one scope rewind.
 * Build: c+ <file> --default --sanitize=none -I. -Ithird_party/ctl shim.o
 * Expected stdout (exact):
 *   MAP size 2
 *   MAP found key 7 value 70
 *   MAP checked missing 1
 *   MAP dropped 1
 */
#include "cplus/cplus.h"
#include "stdlib/datastack.hp"
#include "stdlib/scoped_mem.hp"
#include "examples/cplus_syntax/ctl_datastack_shim.h"

class CtlMap {
    void *handle;
    int released;

    CtlMap(void) {
        this->handle = ctl_noheap_map_create();
        this->released = 0;
    }

    void put(int key, int value) {
        ctl_noheap_map_put(this->handle, key, value);
    }

    int checked_get(int key, int *out_value) {
        return ctl_noheap_map_get(this->handle, key, out_value);
    }

    size_t size(void) {
        return ctl_noheap_map_size(this->handle);
    }

    void drop(void) {
        if (this->released)
            return;
        this->released = 1;
        ctl_noheap_map_destroy(this->handle);
        println("MAP dropped", 1);
    }
};

int main(void) {
    error allocation_error = error();
    stdlib_datastack *datastack = stdlib_thread_datastack(&allocation_error);
    if (datastack == (stdlib_datastack *)0)
        return 1;
    stdlib_scratch_scope reclaim_scope = stdlib_scratch_scope(datastack);
    CtlMap scores = CtlMap();
    scores.put(7, 70);
    scores.put(3, 30);
    int found_value = 0;
    int absent_value = 0;
    scores.checked_get(7, &found_value);
    int absent_status = scores.checked_get(9, &absent_value);
    println("MAP size", scores.size());
    println("MAP found key 7 value", found_value);
    println("MAP checked missing", absent_status == 0 ? 0 : 1);
    return 0;
}
