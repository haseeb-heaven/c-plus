#include <cplus/cplus.h>
#include <stdio.h>

void save_handle(void *p);
void *load_handle(void);

int main(void) {
    int *a = cplus_alloc(sizeof(int));
    *a = 1;
    save_handle(a);
    cplus_release(a);
    int *b = cplus_alloc(sizeof(int));
    *b = 5;
    void *stale = load_handle();
    cplus_release(stale);
    printf("b reads %d\n", *b);
    return 0;
}
