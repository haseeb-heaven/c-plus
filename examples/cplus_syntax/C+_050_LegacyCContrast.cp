/* C+_050_LegacyCContrast.cp - SAFETY MODE: --legacy-c contrast. The same
 * null argument is a [CPLUS-LIFETIME] warning promoted to an error under
 * --default, but legacy C mode accepts it (NOT memory safe). CHECK-ONLY: this
 * snippet is fed to 'c+ check', never linked.
 *
 *   c+ check --default  examples/cplus_syntax/C+_050_LegacyCContrast.cp
 *   c+ check --legacy-c examples/cplus_syntax/C+_050_LegacyCContrast.cp
 */
#include <stddef.h>
#include "cplus/cplus.h"

static void store_value(int *target_cell) {
    *target_cell = 1;
}

int main(void) {
    CPLUS_NULLABLE int *receiver_cell = NULL;
    store_value(receiver_cell);
    return 0;
}
