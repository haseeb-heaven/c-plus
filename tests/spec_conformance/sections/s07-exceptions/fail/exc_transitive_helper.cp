/* spec: EXC-3 -- a call to a same-TU helper that reaches `throw` through
 * another call may throw and bypass a live owner's cleanup. */
#include <stdio.h>
#include "cplus/cplus.h"

resource struct Res { int v; };
void Res_drop(Res *self) { printf("drop\n"); }
static void inner(void) { throw "x"; }
static void wrapper(void) { inner(); }

int main(void) {
    try {
        Res r;
        r.v = 1;
        wrapper();
    } catch (Exception e) {
        printf("caught\n");
    }
    return 0;
}
