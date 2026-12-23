/* spec: OWN-9, NIM -- there is no borrow operator; cplus_borrow does not
 * exist and is reported as an undeclared function. */
#include <stdio.h>
#include "cplus/cplus.h"

resource struct Handle { int id; };
void Handle_drop(Handle *self) { printf("drop\n"); }

int main(void) {
    Handle a;
    a.id = 1;
    printf("%d\n", cplus_borrow(a).id);
    return 0;
}
