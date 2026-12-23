/* spec: GEN-1, TU-2 -- the same program with the .cp extension. */
#include <stdio.h>

int main(void) {
    int total = 0;
    for (int i = 0; i < 4; i++)
        total += i;
    printf("cp %d\n", total);
    return 0;
}
