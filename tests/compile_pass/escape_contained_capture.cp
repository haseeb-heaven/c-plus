#include "cplus/cplus.h"

/* P0.1 compile-pass: valid captures that must NOT be flagged.
 *
 *  1. A `static` local has static storage duration, so storing its address in
 *     a global never dangles.
 *  2. The contained-capture pattern: publish `&local` to a global, use it
 *     through a callback while the frame is alive, then CLEAR the global
 *     before returning.  The global does not outlive the frame.
 */
static int * CPLUS_NULLABLE g_contained = (int * CPLUS_NULLABLE)0;
static int *g_static_slot;

static int read_contained(void) {
    return g_contained ? *g_contained : 0;
}

int main(void) {
    /* static local: address is stable for the whole program */
    static int stable = 41;
    g_static_slot = &stable;

    /* contained capture: cleared before return */
    int local = 7;
    g_contained = &local;
    int seen = read_contained();
    g_contained = (int * CPLUS_NULLABLE)0;

    if (seen != 7)
        return 1;
    if (*g_static_slot != 41)
        return 2;
    return 0;
}
