/* spec: NULL-1 -- a null constant may not be assigned to a non-nullable raw
 * pointer. */
#include <stdio.h>

int main(void) {
    int *p = 0;
    printf("%d\n", p == 0);
    return 0;
}
