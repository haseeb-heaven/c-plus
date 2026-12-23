/* spec: DEC-3 -- auto in a for clause. */
#include <stdio.h>

int main(void) {
    int total = 0;
    for (auto i = 0; i < 3; i++)
        total += i;
    printf("total %d\n", total);
    return 0;
}
