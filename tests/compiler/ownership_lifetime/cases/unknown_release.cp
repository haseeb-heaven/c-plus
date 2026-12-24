#include <cplus/cplus.h>
extern void *saved;
int main(void) {
    int *b = cplus_alloc(sizeof(int));
    *b = 5;
    cplus_release(saved);
    cplus_release(b);
    return 0;
}
