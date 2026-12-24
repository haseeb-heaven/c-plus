#include <cplus/cplus.h>
void consume(int *p);
int main(void) {
    int *p = cplus_alloc(sizeof(int));
    *p = 7;
    consume(p);
    *p = 8;
    cplus_release(p);
    return 0;
}
