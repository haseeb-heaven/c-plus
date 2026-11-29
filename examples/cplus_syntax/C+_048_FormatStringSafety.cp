/* C+_048_FormatStringSafety.cp - SAFETY DIAGNOSTIC: format-string safety
 * under --default. printf() with a non-literal format is rejected with
 * [CPLUS-FFI] (CWE-134); use the format-free print() builtin instead.
 * CHECK-ONLY: this snippet is fed to 'c+ check', never linked.
 *
 *   c+ check --default examples/cplus_syntax/C+_048_FormatStringSafety.cp
 */
#include <stdio.h>
#include "cplus/cplus.h"

int main(void) {
    char user_label[16] = "sensor";
    printf(user_label);
    return 0;
}
