/* spec: BND-4 -- the one-past pointer may be formed but not dereferenced. */
#include <stdio.h>

int main(void) {
    int values[4];
    int *end = values + 4;
    *end = 1;
    printf("%d\n", values[3]);
    return 0;
}
