#include "cplus/cplus.h"

/* P0.1: if one branch stores `&local` in a global and the other clears it, the
 * global dangles on the branch that stored it.  A sound may-analysis must
 * union the branches and report. */
static int * CPLUS_NULLABLE g_branch = (int * CPLUS_NULLABLE)0;

static int f(int c) {
    int local = 1;
    if (c)
        g_branch = &local;                        /* this path dangles */
    else
        g_branch = (int * CPLUS_NULLABLE)0;       /* this path is clear */
    return 0;
}

int main(void) {
    return f(1);
}
