/* spec: OWN-8 -- a borrow may not be used after its owner was destroyed. */
#include <stdio.h>

resource struct Res { int v; };
void Res_drop(Res *self) { printf("drop\n"); }

int main(void) {
    Res r;
    r.v = 1;
    Res *alias = &r;
    Res_drop(&r);
    alias->v = 2;
    printf("%d\n", alias->v);
    return 0;
}
