/* Issue #288: a conditional explicit destructor covers only one path.  The
 * automatic cleanup stays on the untaken path and is skipped on the taken one,
 * so every path still destroys the resource exactly once.  Compiling the drop
 * as an idempotent no-op on a zeroed handle is NOT enough: an arbitrary user
 * destructor reads the (already destroyed) value a second time. */
#include <stdio.h>

static int drops = 0;

resource struct R {
    int id;
};

void R_drop(R *r) {
    drops++;
    printf("drop id=%d\n", r->id);
    r->id = 0;
}

static void run(int c) {
    R a = {c};
    if (c) R_drop(&a);
}

int main(void) {
    run(0);
    printf("after false path: drops=%d\n", drops);
    run(1);
    printf("after true path: drops=%d\n", drops);
    return 0;
}
