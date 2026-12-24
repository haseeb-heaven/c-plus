/* spec: EXC-3, EXC-4 -- a throw with no live owner is accepted, and the catch
 * handler's own owner is destroyed on an early return. */
#include <stdio.h>
#include "cplus/cplus.h"

resource struct Res { int v; };
void Res_drop(Res *self) { printf("drop %d\n", self->v); }

static int one(int k) {
    try {
        Res r;
        r.v = 1;
        Res_drop(&r);
        if (k == 0)
            throw "x";
        printf("try\n");
    } catch (Exception e) {
        Res h;
        h.v = 2;
        if (k == 0)
            return 7;
        printf("catch\n");
    }
    printf("after\n");
    return 0;
}

int main(void) {
    printf("r=%d\n", one(0));
    printf("r=%d\n", one(1));
    return 0;
}
