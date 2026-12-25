#include <cplus/cplus.h>
#include <stdio.h>
static int f(int c) {
    int *p = cplus_alloc(sizeof(int));
    if (c) return -1;
    *p = 1;
    int v = *p;
    cplus_release(p);
    return v;
}
int main(int argc, char **argv) {
    (void)argv;
    printf("%d\n", f(argc > 1));
    return 0;
}
