/* spec: RES-1, RES-3 -- a live resource is destroyed when its scope ends. */
#include <stdio.h>

resource struct Res { int v; };

void Res_drop(Res *self) { printf("drop %d\n", self->v); }

int main(void) {
    Res r;
    r.v = 3;
    printf("body\n");
    return 0;
}
