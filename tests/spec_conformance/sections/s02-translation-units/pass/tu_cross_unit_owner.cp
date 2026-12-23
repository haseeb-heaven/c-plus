/* spec: TU-4, RES-2 -- a resource type declared in a .hp header is registered
 * for the including unit, so its destructor is inserted here. */
#include <stdio.h>
#include "tu_class_helper.hp"

void Handle_drop(Handle *h) { printf("drop %d\n", h->id); }

int main(void) {
    Handle h;
    h.id = 4;
    printf("body\n");
    return 0;
}
