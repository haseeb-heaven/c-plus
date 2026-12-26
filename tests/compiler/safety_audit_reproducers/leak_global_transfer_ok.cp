#include <cplus/cplus.h>
#include <stdio.h>
static int *g_slot;
int make(void) {
    int *p = cplus_alloc(sizeof(int));
    if (!p) return -1;
    *p = 9;
    g_slot = p;
    return *g_slot;
}
int main(void) {
    int v = make();
    printf("%d\n", v);
    return 0;
}
