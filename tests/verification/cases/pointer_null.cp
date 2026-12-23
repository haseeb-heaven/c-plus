/* Deliberately unsound: the callee dereferences a pointer that may be NULL.
 * Expected: a counterexample with the NULL dereference. */
#include <assert.h>

extern int __VERIFIER_nondet_int(void);

static void bump(int *p) { *p = *p + 1; }

int main(void) {
    int slot = 0;
    int *p = &slot;
    if (__VERIFIER_nondet_int()) p = 0;
    bump(p);
    assert(slot == 1);
    return 0;
}
