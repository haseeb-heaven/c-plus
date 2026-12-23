/* spec: OWN-3 -- a second cplus_move of the same binding is diagnosed
 * as "resource 'a' is moved more than once". */
#include <stdio.h>
#include "cplus/cplus.h"

resource struct Handle { int id; };
void Handle_drop(Handle *self) { printf("drop %d\n", self->id); }

int main(void) {
    Handle a;
    a.id = 1;
    Handle b = cplus_move(a);
    Handle c = cplus_move(a);
    printf("%d %d\n", b.id, c.id);
    return 0;
}
