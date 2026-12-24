#include <stdio.h>
static void leak(int **out) { int local = 5; int *q = &local; *out = q; }
int main(void) { int d = 0; int *p = &d; leak(&p); printf("%d\n", *p); return 0; }
