#include <cplus/cplus.h>
#include <stdint.h>
#include <stdio.h>
int main(void) {
    int *p = cplus_alloc(sizeof(int));
    *p = 1;
    uintptr_t raw = (uintptr_t)p;
    cplus_release(p);
    *(int *)raw = 3;
    printf("read %d\n", *(int *)raw);
    return 0;
}
