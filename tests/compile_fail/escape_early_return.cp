#include "cplus/cplus.h"

/* P0.1: an EARLY return while the global still holds `&local` escapes even
 * though the fallthrough path would later clear it.  A sound analysis must
 * check every return path, so this must be rejected. */
static int * CPLUS_NULLABLE g_early = (int * CPLUS_NULLABLE)0;

static int f(int c) {
    int local = 1;
    g_early = &local;
    if (c)
        return 0;                 /* returns with g_early == &local */
    g_early = (int * CPLUS_NULLABLE)0;
    return 0;
}

int main(void) {
    return f(1);
}
