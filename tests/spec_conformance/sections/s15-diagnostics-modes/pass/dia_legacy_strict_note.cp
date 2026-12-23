/* spec: DIA-3 -- --legacy-c --strict is disclosed with a [CPLUS-LEGACY] note
 * instead of a silent clean check. */
#include <stdio.h>

int main(void) {
    printf("legacy strict\n");
    return 0;
}
