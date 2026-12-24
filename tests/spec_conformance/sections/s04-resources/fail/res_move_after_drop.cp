/* spec: RES-7 -- moving a destroyed resource is diagnosed until it is validly
 * reinitialised. */
#include <stdio.h>
#include "cplus/cplus.h"

resource struct Res { int v; };
void Res_drop(Res *self) { printf("drop %d\n", self->v); }

int main(void) {
    Res r;
    r.v = 1;
    Res_drop(&r);
    Res other = cplus_move(r);
    (void)other;
    return 0;
}
