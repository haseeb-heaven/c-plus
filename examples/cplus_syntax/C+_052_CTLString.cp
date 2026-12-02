/* C+ syntax 052: vendored CTL string behind a C ABI shim; the C+ class owns
 * it and drop() releases it once.  c_text() hands a plain const char* across
 * the C ABI to stdio; the C layout is unchanged.  Storage is DataStack-backed.
 * Build: c+ <file> --default --sanitize=none -I. -Ithird_party/ctl shim.o
 * Expected stdout (exact):
 *   STRING length 6 text abcdef
 *   C_ABI prefix=abc
 *   STRING dropped 1
 */
#include "cplus/cplus.h"
#include <stdio.h>
#include "stdlib/datastack.hp"
#include "stdlib/scoped_mem.hp"
#include "examples/cplus_syntax/ctl_datastack_shim.h"

class CtlString {
    void *handle;
    int released;

    CtlString(const char *seed) {
        this->handle = ctl_noheap_str_create(seed);
        this->released = 0;
    }

    void append(const char *suffix) {
        ctl_noheap_str_append(this->handle, suffix);
    }

    size_t length(void) {
        return ctl_noheap_str_size(this->handle);
    }

    const char *c_text(void) {
        return ctl_noheap_str_c_str(this->handle);
    }

    void drop(void) {
        if (this->released)
            return;
        this->released = 1;
        ctl_noheap_str_destroy(this->handle);
        println("STRING dropped", 1);
    }
};

static void emit_c_prefix(const char *text) {
    char prefix[4];
    snprintf(prefix, sizeof(prefix), "%.3s", text);
    printf("C_ABI prefix=%s\n", prefix);
}

int main(void) {
    error allocation_error = error();
    stdlib_datastack *datastack = stdlib_thread_datastack(&allocation_error);
    if (datastack == (stdlib_datastack *)0)
        return 1;
    stdlib_scratch_scope reclaim_scope = stdlib_scratch_scope(datastack);
    CtlString greeting = CtlString("abc");
    greeting.append("def");
    println("STRING length", greeting.length(), "text", greeting.c_text());
    emit_c_prefix(greeting.c_text());
    return 0;
}
