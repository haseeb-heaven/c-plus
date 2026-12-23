/* Issue #288: a resource that is only cleaned up automatically must still be
 * destroyed exactly once at scope exit.  The fix discharges an obligation only
 * for a binding that was explicitly destroyed, never for its scope. */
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

int main(void) {
    R a = {1};
    { R b = {2}; }
    printf("drops=%d\n", drops);
    return 0;
}
