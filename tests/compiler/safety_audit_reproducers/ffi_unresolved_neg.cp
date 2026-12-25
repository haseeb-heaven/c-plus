#include <stdio.h>
extern void opaque(void *p);
int main(void) {
    int local = 1;
    opaque(&local);
    printf("%d\n", local);
    return 0;
}
