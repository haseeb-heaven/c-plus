/* Issue #238: a forward goto inside a block may jump past an owner declared
 * in the enclosing scope.  STRICT must reject it before the generated
 * scope-exit drop reads the uninitialised handle at the label. */
#include <stdio.h>

resource Res { int id; };
void Res_drop(Res *r) { printf("drop %d\n", r->id); r->id = -1; }

int main(void) {
    if (1) { goto end; }
    owned Res r = {7};
    (void)r;
end:
    printf("end\n");
    return 0;
}
