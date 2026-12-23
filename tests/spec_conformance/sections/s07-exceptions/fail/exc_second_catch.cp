/* spec: EXC-2 -- C+ has a single Exception type, so a second catch clause is
 * rejected instead of being ignored. */
#include <stdio.h>
#include "cplus/cplus.h"

int main(void) {
    try {
        throw 1;
    } catch (Exception a) {
        printf("a\n");
    } catch (Exception b) {
        printf("b\n");
    }
    return 0;
}
