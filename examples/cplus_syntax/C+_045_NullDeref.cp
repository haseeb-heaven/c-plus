/* C+_045_NullDeref.cp - SAFETY DIAGNOSTIC: null dereference check across a
 * function boundary under --default. Passing a provable null into a callee
 * that dereferences the parameter is reported with [CPLUS-LIFETIME] as a
 * warning and promoted to an error by the default warning policy.
 * CHECK-ONLY: this snippet is fed to 'c+ check', never linked.
 *
 *   c+ check --default examples/cplus_syntax/C+_045_NullDeref.cp
 */
#include <stddef.h>
#include "cplus/cplus.h"

static void write_cell(CPLUS_NULLABLE int *target_cell) {
    *target_cell = 1;
}

int main(void) {
    write_cell(NULL);
    return 0;
}
