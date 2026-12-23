/* spec: OWN-8 -- passing a tracked value's address to a function is a borrow
 * that is valid while the owner is alive. */
#include <stdio.h>

resource struct Res { int v; };
void Res_drop(Res *self) { printf("drop\n"); }

static void update(Res *r) { r->v = r->v + 1; }

int main(void) {
    Res r;
    r.v = 1;
    update(&r);
    printf("v %d\n", r.v);
    return 0;
}
