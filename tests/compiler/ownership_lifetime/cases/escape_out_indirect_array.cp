#include <stdio.h>
static void leak(int **out) { int local = 5; int *slot[1]; slot[0] = &local; *out = slot[0]; }
int main(void) { int d = 0; int *p = &d; leak(&p); printf("%d\n", *p); return 0; }
