/* Issue #288: repeated explicit destruction of the same resource is reported.
 * The first call dominates every later exit, so the second call can only
 * destroy a value that is already gone. */
#include "cplus/cplus.h"

resource struct R {
    int id;
};

void R_drop(R *r) { (void)r; }

int main(void) {
    R a = {1};
    R_drop(&a);
    R_drop(&a);
    return 0;
}
