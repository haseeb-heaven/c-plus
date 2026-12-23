/* spec: CTL-6 -- longjmp past a live owner is rejected under the default
 * warning policy. */
#include <stdio.h>
#include <setjmp.h>

resource struct Res { int v; };
void Res_drop(Res *self) { printf("drop\n"); }

static jmp_buf env;

int main(void) {
    Res r;
    r.v = 1;
    if (setjmp(env) == 0)
        longjmp(env, 1);
    return 0;
}
