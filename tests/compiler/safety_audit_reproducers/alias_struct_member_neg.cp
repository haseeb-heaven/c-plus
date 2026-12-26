#include <cplus/cplus.h>
struct P { int a; int b; };
static void fill(int *dst, int *src) { *dst = *src + 1; }
int main(void) { struct P p = {1, 2}; fill(&p.a, &p.a); return p.a; }
