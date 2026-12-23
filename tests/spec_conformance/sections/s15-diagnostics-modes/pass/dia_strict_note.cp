/* spec: DIA-5 -- STRICT reports a per-translation-unit note and still accepts
 * a program that has no finding. */
#include <stdio.h>

int main(void) {
    printf("strict ok\n");
    return 0;
}
