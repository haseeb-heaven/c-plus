/* spec: DEC-4 -- for-range over a fixed-size array copies each element. */
#include <stdio.h>

int main(void) {
    int values[] = {1, 2, 3};
    int total = 0;
    for (int v : values) {
        v = v * 10;
        total += v;
    }
    printf("total %d first %d\n", total, values[0]);
    return 0;
}
