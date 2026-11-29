/* C+_046_IntegerOverflow.cp - SAFETY DIAGNOSTIC: checked signed integer
 * overflow under --default. A provably overflowing call to a checked wrapper
 * is reported with [CPLUS-ARITH] and promoted to an error by the default
 * warning policy. Runtime operands use the __cplus_checked_* helpers.
 * CHECK-ONLY: this snippet is fed to 'c+ check', never linked.
 *
 *   c+ check --default examples/cplus_syntax/C+_046_IntegerOverflow.cp
 */
#include "cplus/cplus.h"

static int add_checked(int left_operand, int right_operand) {
    return left_operand + right_operand;
}

int main(void) {
    int overflow_result = add_checked(2147483647, 1);
    return overflow_result == 0 ? 0 : 1;
}
