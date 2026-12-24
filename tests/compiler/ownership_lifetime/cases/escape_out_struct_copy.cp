#include <stdio.h>
struct S { int *p; };
static void leak(struct S *out) { int local = 5; struct S tmp; tmp.p = &local; *out = tmp; }
int main(void) { int d = 0; struct S s; s.p = &d; leak(&s); printf("%d\n", *s.p); return 0; }
