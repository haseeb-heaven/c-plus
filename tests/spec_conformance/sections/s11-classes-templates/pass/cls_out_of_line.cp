/* spec: CLS-4 -- a method declared in the class may be defined out of line. */
#include <stdio.h>

class Box {
    int value;

    Box(int v);
    int get(void);
};

Box::Box(int v) { this->value = v; }
int Box::get(void) { return this->value; }

int main(void) {
    Box b = Box(4);
    printf("value %d\n", b.get());
    return 0;
}
