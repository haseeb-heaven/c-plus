/* spec: BND-3 -- the one-past pointer may be formed and used as a bound. */
#include <stdio.h>

int main(void) {
    int values[4] = {1, 2, 3, 4};
    int *end = values + 4;
    int count = 0;
    for (int *p = values; p != end; p++)
        count++;
    printf("count %d\n", count);
    return 0;
}
