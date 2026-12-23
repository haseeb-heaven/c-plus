/* spec: OWN-4 -- owned states ownership explicitly for a resource value. */
#include <stdio.h>

resource struct Res { int v; };
void Res_drop(Res *self) { printf("drop %d\n", self->v); }

int main(void) {
    owned Res r = {7};
    printf("body %d\n", r.v);
    return 0;
}
