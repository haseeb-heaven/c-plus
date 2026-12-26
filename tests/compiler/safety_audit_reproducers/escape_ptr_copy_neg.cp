#include <stdio.h>
static void leak(int **out, int i) {
    int local = 5;
    int *slot[1];
    slot[0] = &local;
    int **q = slot;
    *out = q[i];
}
int main(void) { int d = 0; int *p = &d; leak(&p, 0); printf("%d\n", *p); return 0; }
