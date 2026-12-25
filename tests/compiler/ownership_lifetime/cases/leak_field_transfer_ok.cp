#include <cplus/cplus.h>
typedef struct box { int *p; } box;
static box make_box(void) {
    int *p = cplus_alloc(sizeof(int));
    if (!p) { box e = {0}; return e; }
    *p = 7;
    box b;
    b.p = p;
    return b;
}
int main(void) {
    box b = make_box();
    if (!b.p) return 1;
    int v = *b.p;
    cplus_release(b.p);
    return v == 7 ? 0 : 1;
}
