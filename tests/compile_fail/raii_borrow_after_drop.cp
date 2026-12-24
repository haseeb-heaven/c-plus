/* Issue #380: borrowing a resource after its explicit destructor ran is a use
 * of a destroyed object until it is validly reinitialised. */
#include "cplus/cplus.h"

resource struct R {
    int id;
};

void R_drop(R *r) { (void)r->id; }

int main(void) {
    R a = {1};
    R_drop(&a);
    R *p = &a;
    (void)p;
    return 0;
}
