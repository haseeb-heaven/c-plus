#include <stdio.h>
struct S { int *slot[1]; };
static void leak(int **out, int i) {
    int local = 5;
    struct S s = {0};
    s.slot[0] = &local;
    *out = s.slot[i];
}
int main(void) { int d = 0; int *p = &d; leak(&p, 0); printf("%d\n", *p); return 0; }
