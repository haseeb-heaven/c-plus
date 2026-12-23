/* spec: CLS-7 -- virtual dispatch is not part of C+ and is rejected. */
#include <stdio.h>

class Base {
    virtual int f(void) { return 1; }
};

int main(void) {
    Base b;
    printf("%d\n", b.f());
    return 0;
}
