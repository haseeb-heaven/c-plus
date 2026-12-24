/* Two callees, each with a C+ runtime check that is safe: a constant index
 * into a local array and a non-null struct pointer dereference.
 * Expected: no Eva alarm across the call graph. */
#include <assert.h>

struct Pair {
    int left;
    int right;
};

static int read_pair(const struct Pair *p) {
    int values[4] = {1, 2, 3, 4};
    return values[2] + p->left;
}

int main(void) {
    struct Pair pair = {5, 6};
    assert(read_pair(&pair) == 8);
    return 0;
}
