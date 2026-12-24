/* spec: RES-6, RES-7 -- a valid re-initialisation after an explicit destroy
 * re-arms the automatic destruction. */
#include <stdio.h>

resource struct Res { int v; };
void Res_drop(Res *self) { printf("drop %d\n", self->v); }
void Res_reinit(Res *self, int v) { self->v = v; }

int main(void) {
    Res r;
    r.v = 1;
    Res_drop(&r);
    Res_reinit(&r, 2);
    printf("end\n");
    return 0;
}
