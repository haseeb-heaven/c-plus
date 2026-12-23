/* Issue #288: discharging cleanup must follow the binding, not the spelling.
 * A shadowing declaration in a nested scope is a different obligation, so the
 * explicitly destroyed outer resource must not hide the inner one -- and the
 * inner drop must not discharge the outer resource either. */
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
    R_drop(&a);
    {
        R a = {2};
        R_drop(&a);
        { R b = {3}; }
    }
    {
        R a = {4};
    }
    printf("drops=%d\n", drops);
    return 0;
}
