/* spec: OWN-3 -- use of a moved-from binding is rejected. */
#include <stdio.h>
#include "cplus/cplus.h"

resource struct Handle { int id; };
void Handle_drop(Handle *self) { printf("drop %d\n", self->id); }

int main(void) {
    Handle a;
    a.id = 1;
    Handle b = cplus_move(a);
    printf("use %d\n", a.id);
    (void)b;
    return 0;
}
