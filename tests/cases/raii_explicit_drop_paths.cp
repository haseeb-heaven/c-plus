/* Issue #288: the obligation is discharged only for the path that really runs
 * the explicit destructor.  Loop bodies, switch bodies, early returns and
 * mutually exclusive branches must keep the automatic cleanup where the
 * explicit call does not reach, and drop it where it always does. */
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

/* Owner declared inside the loop body: every pass destroys its own object. */
static void per_iteration(void) {
    for (int i = 0; i < 2; i++) {
        R inner = {i};
        R_drop(&inner);
    }
}

/* Owner declared outside the loop: one pass's drop covers one pass only, so
 * the scope-exit cleanup must survive for every other pass. */
static void outer_owner(int c) {
    R outer = {c};
    for (int i = 0; i < 2; i++) {
        if (i == 1) R_drop(&outer);
    }
}

/* A statement in a switch body is reached only through its case label. */
static void switch_case(int k) {
    R a = {k};
    switch (k) {
        case 1: R_drop(&a); break;
        default: break;
    }
}

/* Mutually exclusive branches: exactly one of the two calls runs. */
static void either(int c) {
    R a = {c};
    if (c) R_drop(&a); else R_drop(&a);
}

/* A destroy after an early return is still the only drop that runs. */
static int early_return(int c) {
    R a = {10};
    if (c) return 0;
    R_drop(&a);
    return 1;
}

/* A destroy before an early return makes the return cleanup redundant. */
static int late_return(int c) {
    R b = {11};
    R_drop(&b);
    if (c) return 0;
    return 1;
}

int main(void) {
    per_iteration();
    outer_owner(20);
    switch_case(1);
    switch_case(2);
    either(0);
    either(1);
    early_return(1);
    early_return(0);
    late_return(1);
    late_return(0);
    printf("drops=%d\n", drops);
    return 0;
}
