/* Issue 1: if metadata recording fails, stdlib_alloc must release the fresh
 * block and return NULL.  Callers must never observe an untracked checked
 * allocation. */
#include <stdio.h>
#include "cplus/cplus.h"
#include "stdlib/error.hp"

static int g_hook_calls;

static void * CPLUS_NULLABLE oom_calloc(size_t count, size_t size) {
    (void)count;
    (void)size;
    ++g_hook_calls;
    return (void *)0;
}

int main(void) {
    stdlib_meta_slot *saved_tab = stdlib_state.meta_tab;
    size_t saved_cap = stdlib_state.meta_cap;
    size_t saved_used = stdlib_state.meta_used;
    size_t saved_live = stdlib_state.meta_live;
    void *p;
    int failures = 0;
    int i;
    stdlib_meta_slot *full;

    stdlib_telemetry_set_enabled(1);
    stdlib_telemetry_reset();
    stdlib_state.meta_tab = (stdlib_meta_slot *)0;
    stdlib_state.meta_cap = 0u;
    stdlib_state.meta_used = 0u;
    stdlib_state.meta_live = 0u;

    stdlib_meta_set_calloc_hook(oom_calloc);
    g_hook_calls = 0;
    p = stdlib_alloc(32u);
    if (p != (void *)0) ++failures;
    if (g_hook_calls < 1) ++failures;
    if (stdlib_state.meta_lock != 0) ++failures;

    /* Also exercise a full table where growth fails and no tombstone exists. */
    full = (stdlib_meta_slot *)calloc(4u, sizeof(stdlib_meta_slot));
    if (full == (stdlib_meta_slot *)0) {
        ++failures;
    } else {
        int keys[8];
        stdlib_state.meta_tab = full;
        stdlib_state.meta_cap = 4u;
        stdlib_state.meta_used = 4u;
        stdlib_state.meta_live = 4u;
        for (i = 0; i < 4; ++i) {
            full[i].ptr = (const void *)&keys[i];
            full[i].byte_size = 16u;
            full[i].elem_size = 1u;
            full[i].generation = (unsigned long long)(i + 1);
        }
        g_hook_calls = 0;
        p = stdlib_alloc(24u);
        if (p != (void *)0) ++failures;
        if (g_hook_calls < 1) ++failures;
        if (stdlib_state.meta_live != 4u) ++failures;
        if (stdlib_state.meta_lock != 0) ++failures;
    }
    if (full != (stdlib_meta_slot *)0) {
        if (stdlib_state.meta_tab == full)
            stdlib_state.meta_tab = (stdlib_meta_slot *)0;
        free(full);
        full = (stdlib_meta_slot *)0;
    }

    stdlib_meta_set_calloc_hook((stdlib_meta_calloc_fn)0);
    stdlib_state.meta_tab = saved_tab;
    stdlib_state.meta_cap = saved_cap;
    stdlib_state.meta_used = saved_used;
    stdlib_state.meta_live = saved_live;
    stdlib_telemetry_set_enabled(0);
    stdlib_alloc_fail_reset();

    print(failures == 0 ? "META_RECORD_ALLOC_FAILURE_OK" : "META_RECORD_ALLOC_FAILURE_BAD");
    return failures == 0 ? 0 : 1;
}
