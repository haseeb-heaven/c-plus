/* spec: CLS-1 -- self is the same receiver as this. */
#include <stdio.h>

class Box {
    int value;

    Box(int v) { self->value = v; }
    int get(void) { return self->value; }
};

int main(void) {
    Box b = Box(9);
    printf("value %d\n", b.get());
    return 0;
}
