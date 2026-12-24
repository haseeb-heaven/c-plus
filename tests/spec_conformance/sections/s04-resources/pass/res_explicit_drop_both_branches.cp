/* spec: RES-6, RES-7 -- destroys in mutually exclusive branches are one
 * destruction per path, never a duplicate destroy of one object. */
#include <stdio.h>

resource struct Res { int v; };
void Res_drop(Res *self) { printf("drop %d\n", self->v); }

static void body(int flag) {
    Res r;
    r.v = 4;
    if (flag)
        Res_drop(&r);
    else
        Res_drop(&r);
    printf("end %d\n", flag);
}

int main(void) {
    body(1);
    body(0);
    return 0;
}
