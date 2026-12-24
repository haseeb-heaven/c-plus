/* spec: RES-7 -- borrowing a destroyed resource is diagnosed until it is
 * validly reinitialised. */
#include <stdio.h>

resource struct Res { int v; };
void Res_drop(Res *self) { printf("drop %d\n", self->v); }

int main(void) {
    Res r;
    r.v = 1;
    Res_drop(&r);
    Res *alias = &r;
    (void)alias;
    return 0;
}
