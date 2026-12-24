#include <stdio.h>
struct T { int x; };
static void leak(int **out) { struct T t = {5}; *out = &t.x; }
int main(void) { int d = 0; int *p = &d; leak(&p); printf("%d\n", *p); return 0; }
