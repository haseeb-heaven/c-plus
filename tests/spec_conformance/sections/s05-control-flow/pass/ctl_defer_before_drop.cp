/* spec: CTL-1 -- a deferred statement runs before the scope's automatic
 * destruction. */
#include <stdio.h>

resource struct Res { int v; };
void Res_drop(Res *self) { printf("drop\n"); }

int main(void) {
    Res r;
    r.v = 1;
    defer printf("defer\n");
    printf("body\n");
    return 0;
}
