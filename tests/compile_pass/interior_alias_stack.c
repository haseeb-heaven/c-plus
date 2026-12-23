/* Interior pointers into stack arrays are ordinary C and must stay accepted. */
#include <stdio.h>

int main(void) {
    int buf[8];
    int *mid = buf + 3;
    *mid = 5;
    printf("%d\n", mid[0]);
    return 0;
}
