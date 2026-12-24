#include <stdio.h>
struct S { int *p; };
static void leak(struct S *out) { int local = 5; out->p = &local; }
int main(void) {
    struct S s;
    leak(&s);
    printf("%d\n", *s.p);
    return 0;
}
