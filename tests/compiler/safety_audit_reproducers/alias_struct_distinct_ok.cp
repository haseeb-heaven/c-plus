#include <cplus/cplus.h>
#include <stdio.h>
struct P { int a; int b; };
static void fill(int *dst, int *src) { *dst = *src + 1; }
int main(void) {
    struct P p = {1, 2};
    fill(&p.a, &p.b);
    printf("%d %d\n", p.a, p.b);
    return 0;
}
