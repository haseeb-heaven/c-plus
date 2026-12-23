/* spec: GEN-1, TU-2 -- an ordinary C17 program keeps its meaning under .c. */
#include <stdio.h>

int main(void) {
    int total = 0;
    for (int i = 0; i < 4; i++)
        total += i;
    printf("c17 %d\n", total);
    return 0;
}
