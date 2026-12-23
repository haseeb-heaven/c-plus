/* spec: DEC-6 -- a declaration in the if condition covers both branches. */
#include <stdio.h>

int main(void) {
    if (int x = 5; x > 3) {
        printf("big %d\n", x);
    } else {
        printf("small %d\n", x);
    }
    return 0;
}
