/* Issue #288: a resource used after its destructor ran is diagnosed.  The
 * destroy call dominates every later statement here, so the field access reads
 * a destroyed value. */
#include "cplus/cplus.h"

resource struct R {
    int id;
};

void R_drop(R *r) { (void)r->id; }

int main(void) {
    R a = {1};
    R_drop(&a);
    return a.id;
}
