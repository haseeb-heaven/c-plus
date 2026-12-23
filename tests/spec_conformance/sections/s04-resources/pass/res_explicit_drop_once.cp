/* spec: RES-6 -- an explicit destructor call discharges the obligation: the
 * scope exit must not destroy the value a second time. */
#include <stdio.h>

resource struct Res { int v; };
void Res_drop(Res *self) { printf("drop %d\n", self->v); }

int main(void) {
    Res r;
    r.v = 3;
    Res_drop(&r);
    printf("after\n");
    return 0;
}
