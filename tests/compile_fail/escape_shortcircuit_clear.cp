#include "cplus/cplus.h"

/* P0.1: a clear of the global performed only as the right operand of `&&`
 * does not run on every path.  When the left operand is false, the temporary
 * still holds the address of `local` when this function returns, so the
 * escape must be reported. */
static int * CPLUS_NULLABLE g_short_circuit = (int * CPLUS_NULLABLE)0;

int main(int argc, char **argv) {
    (void)argv;
    int local = 1;
    g_short_circuit = &local;
    int clear = argc > 5;
    clear && (g_short_circuit = (int * CPLUS_NULLABLE)0);
    return 0;
}
