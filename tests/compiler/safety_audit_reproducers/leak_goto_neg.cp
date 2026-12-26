#include <cplus/cplus.h>
#include <stdio.h>
static int f(int c) {
    int *p = cplus_alloc(sizeof(int));
    if (c) goto out;
    cplus_release(p);
    return 0;
out:
    return -1;
}
int main(void) {
    printf("%d\n", f(0));
    return 0;
}
