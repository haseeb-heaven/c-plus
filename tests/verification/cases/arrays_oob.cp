/* Deliberately unsound: the index comes from an external input, so the C+
 * front end cannot decide it statically and still lowers the write.
 * Expected: a counterexample that writes outside the 4-element array. */
#include <assert.h>

extern int __VERIFIER_nondet_int(void);

int main(void) {
    int a[4];
    int index = __VERIFIER_nondet_int();
    a[index] = 1;
    assert(a[index] == 1);
    return 0;
}
