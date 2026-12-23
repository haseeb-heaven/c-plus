/* Deliberately unsound: the product of two external inputs can overflow a
 * signed int.  Safe mode rejects it as a C+ diagnostic, so the manifest checks
 * legacy C mode, where only the independent backend can find the overflow. */
#include <assert.h>

extern int __VERIFIER_nondet_int(void);

int main(void) {
    int x = __VERIFIER_nondet_int();
    int y = __VERIFIER_nondet_int();
    int z = x * y;
    assert(z == 0 || z / y == x);
    return 0;
}
