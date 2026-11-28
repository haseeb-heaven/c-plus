/* C+_047_ShiftOverflow.cp - SAFETY DIAGNOSTIC: checked shift count under
 * --default. A shift count that is not less than the left operand's width is
 * reported with [CPLUS-FFI] and promoted to an error by the default warning
 * policy. CHECK-ONLY: this snippet is fed to 'c+ check', never linked.
 *
 *   c+ check --default examples/cplus_syntax/C+_047_ShiftOverflow.cp
 */
#include "cplus/cplus.h"

static int shift_value(int source_value) {
    return source_value << 32;
}

int main(void) {
    int shifted_value = shift_value(1);
    return shifted_value == 0 ? 0 : 1;
}
