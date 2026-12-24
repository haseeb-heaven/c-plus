#include <cplus/cplus.h>
static void fill(int *dst, int *src) { *dst = *src + 1; }
int main(void) {
    int x = 1;
    int *p = &x;
    fill(p, p);
    return x;
}
