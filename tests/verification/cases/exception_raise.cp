/* Exception lowering calls the exception runtime, which the model does not
 * implement.  Expected: UNSUPPORTED with the unmodelled entry points named,
 * never a PASS. */
#include "cplus/cplus.h"
int main(void) {
    try { throw 1; }
    catch (Exception e) { (void)e; }
    return 0;
}
