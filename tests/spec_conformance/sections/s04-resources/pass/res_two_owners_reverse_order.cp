/* spec: RES-3 -- destruction within a scope is in reverse declaration order. */
#include <stdio.h>

resource struct A { int v; };
resource struct B { int v; };
void A_drop(A *self) { printf("drop a\n"); }
void B_drop(B *self) { printf("drop b\n"); }

int main(void) {
    A a;
    B b;
    a.v = 1;
    b.v = 2;
    printf("body\n");
    return 0;
}
