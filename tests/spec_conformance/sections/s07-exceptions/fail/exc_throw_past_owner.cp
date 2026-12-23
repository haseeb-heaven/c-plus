/* spec: EXC-3 -- a throw may not leave a scope with a live resource owner. */
#include <stdio.h>
#include "cplus/cplus.h"

resource struct Res { int v; };
void Res_drop(Res *self) { printf("drop\n"); }

int main(void) {
    try {
        Res r;
        r.v = 1;
        throw 1;
    } catch (Exception e) {
        printf("caught %d\n", e.code);
    }
    return 0;
}
