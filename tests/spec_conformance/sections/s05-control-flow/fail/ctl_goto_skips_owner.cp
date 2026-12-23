/* spec: CTL-6 -- a goto that skips a live owner is rejected under the default
 * warning policy. */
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
