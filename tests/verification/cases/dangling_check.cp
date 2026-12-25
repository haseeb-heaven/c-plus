/* The live-allocation side table is not modelled, so cplus_check_live stays
 * UNSUPPORTED rather than being approximated. */
#include "cplus/cplus.h"
int main(void) {
    void *p = cplus_alloc(8);
    cplus_check_live(p);
    cplus_release(p);
    return 0;
}
