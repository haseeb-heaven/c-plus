/* Issue #287: an unsupported scalar destination must be rejected by the
 * compiler, not turned into a run-time managed-string allocation failure. */
#include "cplus/cplus.h"
#include "stdlib/ctl/string.hp"

int main(void) {
    long double value = 0;
    scan(value);
    return 0;
}
