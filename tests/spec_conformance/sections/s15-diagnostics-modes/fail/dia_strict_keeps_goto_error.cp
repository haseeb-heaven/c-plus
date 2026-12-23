/* spec: DIA-2 -- --strict keeps its findings as errors even with --no-werror. */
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
