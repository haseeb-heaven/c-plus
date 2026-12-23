/* spec: DIA-7 -- the JSON diagnostics record carries the stable code. */
#include <stdio.h>

int main(void) {
    int values[4];
    values[4] = 1;
    printf("%d\n", values[0]);
    return 0;
}
