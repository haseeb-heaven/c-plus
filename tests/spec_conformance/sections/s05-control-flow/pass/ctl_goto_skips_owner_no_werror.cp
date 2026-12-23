/* spec: CTL-6 -- when the warning is downgraded with --no-werror the program
 * still compiles and the owner is NOT destroyed: the documented unsafe outcome
 * of ignoring the diagnostic. */
#include <stdio.h>

resource struct Res { int v; };
void Res_drop(Res *self) { printf("drop\n"); }

int main(void) {
    if (1) {
        Res r;
        r.v = 1;
        goto out;
    }
out:
    printf("out\n");
    return 0;
}
