/* spec: RES-3 -- an early return destroys the live owner of the returning scope. */
#include <stdio.h>

resource struct Res { int v; };
void Res_drop(Res *self) { printf("drop %d\n", self->v); }

static int body(int early) {
    Res r;
    r.v = 9;
    printf("body\n");
    if (early)
        return 1;
    return 0;
}

int main(void) {
    int rc = body(1);
    printf("rc %d\n", rc);
    return 0;
}
