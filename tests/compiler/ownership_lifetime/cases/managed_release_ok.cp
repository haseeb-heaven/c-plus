#include <cplus/cplus.h>
typedef struct Buf { int size; } Buf;
static int make(void) {
    managed Buf *b = cplus_new(Buf);
    b->size = 1;
    return b->size;
}
int main(void) { return make() == 1 ? 0 : 1; }
