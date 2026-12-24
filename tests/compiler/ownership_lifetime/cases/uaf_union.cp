#include <cplus/cplus.h>
#include <stdio.h>
union U { int *p; unsigned long long bits; };
int main(void) {
    int *p = cplus_alloc(sizeof(int));
    *p = 1;
    union U u; u.p = p;
    cplus_release(p);
    printf("read %d\n", *u.p);
    return 0;
}
