/* spec: CLS-7 -- inheritance is not part of C+ and is rejected. */
#include <stdio.h>

class Base { int x; };
class Derived : public Base { int y; };

int main(void) {
    printf("ok\n");
    return 0;
}
