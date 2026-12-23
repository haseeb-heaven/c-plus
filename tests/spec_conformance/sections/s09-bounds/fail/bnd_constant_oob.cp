/* spec: BND-1 -- a constant subscript outside the extent is rejected. */
#include <stdio.h>

int main(void) {
    int values[4];
    values[4] = 1;
    printf("%d\n", values[0]);
    return 0;
}
