/* Issue #380: moving a resource after its explicit destructor ran is a use of
 * a destroyed object until it is validly reinitialised. */
#include "cplus/cplus.h"

resource struct R {
    int id;
};

void R_drop(R *r) { (void)r->id; }

int main(void) {
    R a = {1};
    R_drop(&a);
    R b = cplus_move(a);
    (void)b;
    return 0;
}
