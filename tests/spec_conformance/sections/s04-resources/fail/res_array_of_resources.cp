/* spec: RES-8 -- arrays of resource elements have no automatic element cleanup. */
#include <stdio.h>

resource struct Res { int v; };
void Res_drop(Res *self) { printf("drop %d\n", self->v); }

int main(void) {
    Res arr[2];
    arr[0].v = 1;
    printf("body\n");
    return 0;
}
