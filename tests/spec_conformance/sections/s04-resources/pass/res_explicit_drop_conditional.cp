/* spec: RES-6 -- a conditional explicit drop still destroys exactly once on
 * either path. */
#include <stdio.h>

resource struct Res { int v; };
void Res_drop(Res *self) { printf("drop %d\n", self->v); }

static int body(int flag) {
    Res r;
    r.v = 4;
    if (flag)
        Res_drop(&r);
    printf("end %d\n", flag);
    return 0;
}

int main(void) {
    body(1);
    body(0);
    return 0;
}
