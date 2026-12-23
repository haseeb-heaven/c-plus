/* spec: RES-9 -- a resource returned by value moves to the caller's binding. */
#include <stdio.h>

resource struct Res { int v; };
void Res_drop(Res *self) { printf("drop %d\n", self->v); }

static Res make(int v) {
    Res r;
    r.v = v;
    return r;
}

int main(void) {
    Res a = make(3);
    printf("got %d\n", a.v);
    return 0;
}
