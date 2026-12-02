/* C+_009_CheckedArithmetic.cp - ADVANCED: cplus_checked arithmetic and C+
 * diagnostics. CHECK-ONLY: this snippet is fed to 'c+ check', never linked.
 *   c+ check --default <file>  -> warning: [CPLUS-ARITH] signed integer
 *                                 overflow in call to 'add_checked'
 *                                plus "1 C+ warning(s) treated as errors".
 *   c+ check --strict <file>   -> error: [CPLUS-ARITH] same message.
 * Runtime equivalents are the __cplus_checked_* helpers in cplus/cplus.h.
 */
#include "cplus/cplus.h"

static int add_checked(int a, int b) {
    return a + b;
}

int main(void) {
    int bad = add_checked(2147483647, 1);
    return bad == 0 ? 0 : 1;
}
