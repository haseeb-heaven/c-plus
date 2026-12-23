/* spec: RES-4 -- a live resource value may not be copied implicitly. */
#include <stdio.h>

resource struct Res { int id; };
void Res_drop(Res *self) { printf("drop\n"); }

int main(void) {
    Res a;
    a.id = 1;
    Res b = a;
    printf("%d\n", b.id);
    return 0;
}
