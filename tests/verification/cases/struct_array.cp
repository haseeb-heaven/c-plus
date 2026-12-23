/* Struct holding an array plus its own element count, filled and read through
 * functions.  Exercises the lowered struct ABI and the C+ bounds checks that
 * are attached to the array field.
 * Expected: no violation within the bound. */
#include <assert.h>

struct Batch {
    int items[8];
    int used;
};

static void fill(struct Batch *b, int count) {
    for (int i = 0; i < count; i++) b->items[i] = i + 1;
    b->used = count;
}

static int total(const struct Batch *b) {
    int sum = 0;
    for (int i = 0; i < b->used; i++) sum += b->items[i];
    return sum;
}

int main(void) {
    struct Batch b;
    fill(&b, 5);
    assert(total(&b) == 15);
    return 0;
}
