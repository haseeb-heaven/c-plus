/* spec: RES-7, NIM -- a second explicit destructor call on the same object is
 * not diagnosed today. Recorded, not required to pass. */
#include <stdio.h>

resource struct Res { int v; };
void Res_drop(Res *self) { printf("drop %d\n", self->v); }

int main(void) {
    Res r;
    r.v = 1;
    Res_drop(&r);
    Res_drop(&r);
    printf("end\n");
    return 0;
}
