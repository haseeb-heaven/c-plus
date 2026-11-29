/* Issue #238: a returned owner must survive the drops inserted before the
 * return, including parenthesised and conditional return expressions.  A
 * read through an owner is not a transfer and must still be cleaned up. */
#include <stdio.h>
#include "cplus/cplus.h"

resource Res { int id; };

void Res_drop(Res *r) {
    printf("drop %d\n", r->id);
    r->id = -1;
}

static Res paren_res(void) {
    owned Res r = {10};
    return (r);
}

static Res ternary_res(int c) {
    owned Res r1 = {11};
    owned Res r2 = {12};
    return (c ? r1 : r2);
}

static int read_through(void) {
    owned Res r = {13};
    return r.id == 13;
}

int main(void) {
    owned Res a = paren_res();
    printf("paren=%d\n", a.id);
    owned Res b = ternary_res(1);
    printf("ternary=%d\n", b.id);
    printf("read=%d\n", read_through());
    return 0;
}
