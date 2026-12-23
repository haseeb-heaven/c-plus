/* spec: RES-3 -- a resource declared in a loop body is destroyed each iteration,
 * including on continue and break. */
#include <stdio.h>

resource struct Res { int v; };
void Res_drop(Res *self) { printf("drop %d\n", self->v); }

int main(void) {
    for (int i = 0; i < 3; i++) {
        Res r;
        r.v = i;
        if (i == 0)
            continue;
        if (i == 2)
            break;
    }
    printf("end\n");
    return 0;
}
