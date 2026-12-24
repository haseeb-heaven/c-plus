#include <stdio.h>
struct S { int *p; };
static void attach(struct S *out, int *buf) { out->p = buf; }
int main(void) {
    int storage = 7;
    struct S s;
    attach(&s, &storage);
    printf("%d\n", *s.p);
    return 0;
}
