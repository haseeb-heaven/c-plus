/* spec: CLS-2 -- methods are not stored in the object, so the layout is the
 * layout of the fields. */
#include <stdio.h>

class Pair {
    int a;
    int b;

    Pair(int x, int y) {
        this->a = x;
        this->b = y;
    }
    int sum(void) { return this->a + this->b; }
};

int main(void) {
    Pair p = Pair(1, 2);
    printf("size %zu sum %d\n", sizeof(Pair), p.sum());
    return 0;
}
