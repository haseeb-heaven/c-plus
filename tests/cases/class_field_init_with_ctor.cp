/* Issue #336: a class that declares a constructor still runs the declared
 * field initializers of a bare declaration, and runs them once, before the
 * constructor body.  A constructor that assigns the same field therefore
 * wins over the declared initializer, which pins the order.  A C struct
 * keeps its plain uninitialised declaration: no constructor is invented. */
#include <stdio.h>

class Defaulted {
    int x = 5;
    Defaulted(void) { }
    int y = 6;
    int get(void) { return this->x + this->y; }
};

class Overwritten {
    int value = 1;
    int seen = 0;
    Overwritten(void) {
        this->seen = this->value;
        this->value = 99;
    }
    int get(void) { return this->value * 100 + this->seen; }
};

class CtorOnly {
    int v;
    CtorOnly(void) { this->v = 42; }
    int get(void) { return this->v; }
};

struct Plain {
    int a;
    int b;
};

int main(void) {
    Defaulted d;
    Overwritten o;
    CtorOnly c;
    struct Plain p;
    p.a = 3;
    p.b = 4;
    printf("defaulted=%d overwritten=%d ctor_only=%d plain=%d\n", d.get(),
           o.get(), c.get(), p.a + p.b);
    return 0;
}
