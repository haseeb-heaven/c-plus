/* spec: RES-3 -- an inner scope is destroyed before the enclosing one. */
#include <stdio.h>

resource struct Outer { int v; };
resource struct Inner { int v; };
void Outer_drop(Outer *self) { printf("drop outer\n"); }
void Inner_drop(Inner *self) { printf("drop inner\n"); }

int main(void) {
    Outer o;
    o.v = 1;
    {
        Inner i;
        i.v = 2;
        printf("inner scope\n");
    }
    printf("outer scope\n");
    return 0;
}
