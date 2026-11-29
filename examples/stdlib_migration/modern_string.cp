/* Issue #250 stdlib migration: Goose-style modern C+ string APIs.
 *
 * Demonstrates the allocator-aware, RAII string vocabulary from
 * stdlib/string.hp (owned string + token-checked string_view) on the
 * calling thread's scoped data stack, with one-store scope release.
 *
 * No raw heap in the hot loop: every string byte comes from the scratch
 * allocator bound to the data stack.  The test builds with -DCPLUS_NO_HEAP,
 * so a direct malloc/cplus_alloc/stdlib_alloc in this source would not
 * compile.  No Goose source is copied; this is C+ using this repo's APIs.
 *
 * Output is one deterministic line with an FNV-1a checksum of all view
 * bytes, so an external runner can verify that the work actually ran.
 */
#include <stdio.h>
#include "cplus/cplus.h"
#include "stdlib/error.hp"
#include "stdlib/datastack.hp"
#include "stdlib/scoped_mem.hp"
#include "stdlib/string.hp"
#include "stdlib/no_heap.hp"  /* policy macros AFTER the headers */

#define MODERN_STRING_ROUNDS 128
#define MODERN_STRING_PARTS 8

int main(void) {
    error e = error();
    stdlib_scoped_stack *ds = stdlib_scoped_stack_current(&e);
    stdlib_allocator scratch = stdlib_scoped_allocator();
    unsigned long long checksum = 1469598103934665603ULL;
    size_t baseline;
    int failures = 0;
    int round;

    stdlib_set_error_callback((stdlib_error_callback)0);
    if (ds == (stdlib_scoped_stack *)0) {
        printf("MODERN_STRING fatal datastack\n");
        return 2;
    }
    baseline = (size_t)(ds->top - ds->base);

    for (round = 0; round < MODERN_STRING_ROUNDS; ++round) {
        /* RAII frame: drop() restores the bump pointer in one store and
         * retires lifetime tokens for every byte allocated in the round. */
        stdlib_scratch_scope frame = stdlib_scratch_scope(ds);
        string line = string_in(&scratch, "frame");
        string_view view;
        char part[24];
        int i;

        for (i = 0; i < MODERN_STRING_PARTS; ++i) {
            snprintf(part, sizeof(part), "|%d:%04x", round,
                     (round * 37 + i) & 0xFFFF);
            if (line.append(part) != 0) {
                ++failures;
                break;
            }
        }

        /* Modern API surface: owned size, borrowed view, search and
         * UTF-8 validation; all content reads go through the live view. */
        view = line.to_view();
        if (view.is_live() != 1 || view.data() == (const char *)0 ||
            view.size() != line.size() || view.is_valid_utf8() != 1 ||
            line.find("|") != 5) {
            ++failures;
        } else {
            const char *bytes = view.data();
            size_t n = view.size();
            size_t k;
            for (k = 0; k < n; ++k) {
                checksum ^= (unsigned long long)(unsigned char)bytes[k];
                checksum *= 1099511628211ULL;
            }
        }

        /* RAII release: dropping the owner retires the view token, then the
         * frame rewinds every scratch byte.  A stale view reads as dead. */
        line.drop();
        if (view.is_live() != 0 || view.data() != (const char *)0)
            ++failures;
        frame.drop();
        if ((size_t)(ds->top - ds->base) != baseline)
            ++failures;
    }

    printf("MODERN_STRING rounds=%d checksum=%llu failures=%d\n",
           MODERN_STRING_ROUNDS, checksum, failures);
    return failures == 0 ? 0 : 1;
}
