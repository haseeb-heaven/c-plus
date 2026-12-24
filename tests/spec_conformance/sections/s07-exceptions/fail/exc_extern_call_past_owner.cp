/* spec: EXC-3 -- a call into another translation unit may throw and bypass the
 * cleanup of a live owner inside the try region. */
#include <stdio.h>
#include "cplus/cplus.h"

resource struct Res { int v; };
void Res_drop(Res *self) { printf("drop\n"); }
extern void other_tu_may_throw(void);

int main(void) {
    try {
        Res r;
        r.v = 1;
        other_tu_may_throw();
    } catch (Exception e) {
        printf("caught\n");
    }
    return 0;
}
