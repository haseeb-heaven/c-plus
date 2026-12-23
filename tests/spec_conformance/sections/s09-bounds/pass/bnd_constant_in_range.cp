/* spec: BND-1 -- in-range constant subscripts compile and run. */
#include <stdio.h>

int main(void) {
    int values[4] = {1, 2, 3, 4};
    int total = values[0] + values[3];
    printf("total %d\n", total);
    return 0;
}
