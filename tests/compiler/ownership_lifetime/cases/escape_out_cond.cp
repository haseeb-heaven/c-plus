#include <stdio.h>
static void leak(int **out, int c) { int a = 5, b = 6; *out = c ? &a : &b; }
int main(void) { int d = 0; int *p = &d; leak(&p, 1); printf("%d\n", *p); return 0; }
