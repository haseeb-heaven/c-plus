#include <stdio.h>
#include <stdlib.h>

typedef struct VecBuf {
    int *items;
    int count;
} VecBuf;

static void buf_free(VecBuf *self, int *p) {
    (void)self;
    free(p);
}

static void consume_live(const int *p) {
    printf("val=%d\n", p[0]);
}

int main(void) {
    VecBuf v;
    v.items = malloc(4 * sizeof(int));
    if (!v.items) return 1;
    v.items[0] = 42;
    v.count = 1;

    int *fresh = malloc(4 * sizeof(int));
    if (!fresh) {
        free(v.items);
        return 1;
    }
    fresh[0] = 99;

    buf_free(&v, v.items);
    v.items = fresh;
    consume_live(v.items);
    free(v.items);
    return 0;
}
