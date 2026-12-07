#include "cplus/cplus.h"

/* P0.1: a CONDITIONAL clear does not prove the global is cleared on every
 * return path.  Here `g` holds `&local` and is only cleared when argc > 5, so
 * on the common path the frame-local address escapes and dangles.  This must
 * be rejected. */
static int * CPLUS_NULLABLE g_cond = (int * CPLUS_NULLABLE)0;

int main(int argc, char **argv) {
    (void)argv;
    int local = 1;
    g_cond = &local;
    if (argc > 5)
        g_cond = (int * CPLUS_NULLABLE)0;  /* only cleared on one path */
    return 0;
}
