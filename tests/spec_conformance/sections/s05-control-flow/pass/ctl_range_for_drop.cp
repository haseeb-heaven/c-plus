/* spec: CTL-3, DEC-4 -- a resource declared inside a for-range body belongs to
 * that iteration and is destroyed before the next one begins. */
#include <stdio.h>

resource struct Res { int v; };
void Res_drop(Res *self) { printf("drop %d\n", self->v); }

int main(void) {
    int values[] = {1, 2};
    for (int value : values) {
        Res r;
        r.v = value;
        printf("iteration %d\n", value);
    }
    printf("end\n");
    return 0;
}
