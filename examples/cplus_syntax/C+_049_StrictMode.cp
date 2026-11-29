/* C+_049_StrictMode.cp - SAFETY MODE: --strict promotes an unverified
 * operation from a warning to a direct error. The division below cannot be
 * proven safe in either mode: --default reports [CPLUS-ARITH] as a warning
 * plus the warning-as-error policy line, --strict reports it as an error.
 * CHECK-ONLY: this snippet is fed to 'c+ check', never linked.
 *
 *   c+ check --default examples/cplus_syntax/C+_049_StrictMode.cp
 *   c+ check --strict  examples/cplus_syntax/C+_049_StrictMode.cp
 */
#include "cplus/cplus.h"

static int divide_values(int dividend, int divisor) {
    return dividend / divisor;
}

int main(void) {
    return divide_values(10, 2);
}
