#include <cplus/cplus.h>
#include <stdio.h>
static int f(int c) {
    int *p = cplus_alloc(sizeof(int));
    switch (c) {
    case 0:
        cplus_release(p);
        break;
    default:
        return -1;
    }
    return 0;
}
int main(void) {
    printf("%d\n", f(0));
    return 0;
}
