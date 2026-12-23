/* spec: OWN-2 -- cplus_move transfers ownership to the destination, which is
 * the single owner destroyed at scope exit. */
#include <stdio.h>
#include "cplus/cplus.h"

resource struct Handle { int id; };
void Handle_drop(Handle *self) { printf("drop %d\n", self->id); }

int main(void) {
    Handle a;
    a.id = 1;
    Handle b = cplus_move(a);
    printf("b %d\n", b.id);
    return 0;
}
