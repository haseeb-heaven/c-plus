/* Issue #339: a braced `defer { ... }` body is one statement.  It must run
 * exactly once, at scope exit, in LIFO order with the other defers of the
 * scope and after the destructor of an owner declared in that scope. */
#include <stdio.h>

resource struct D {
    int id;
};

void D_drop(D *d) {
    printf("drop %d\n", d->id);
}

int main(void) {
    printf("start\n");
    {
        D d = {9};
        defer { printf("defer-a\n"); }
        defer { printf("defer-b\n"); }
        printf("body\n");
    }
    defer { printf("main-defer\n"); }
    printf("end\n");
    return 0;
}
