#include <cplus/cplus.h>
static int *id(int *x) { return x; }
static void fill(int *dst, int *src) { *dst = *src + 1; }
int main(void) { int x = 1; int *p = &x; fill(id(p), p); return x; }
