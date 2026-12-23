/* spec: ARI-5 -- checked arithmetic is a library feature with defined overflow
 * reporting. */
#include <stdio.h>
#include "stdlib/advanced_types.hp"

int main(void) {
    int32 sum = 0;
    int overflowed = int32_add_checked(2147483647, 1, &sum) == 0;
    int exact = int32_add_checked(1, 2, &sum) == 1;
    printf("overflow %d exact %d sum %d\n", overflowed, exact, (int)sum);
    return 0;
}
