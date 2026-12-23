/* Releasing the owning field, not the field's interior view. */
#include "cplus/cplus.h"

struct buffer {
    char *data;
    long size;
};

int main(void) {
    struct buffer b;
    b.data = cplus_alloc(32);
    b.size = 32;
    char *cursor = b.data + 8;
    *cursor = 'z';
    cplus_release(b.data);
    return 0;
}
