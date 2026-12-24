/* A double from external input may be out of range for int or NaN, which is
 * undefined behaviour on conversion to int.  Safe mode lowers the cast
 * unchanged and the backend has to catch it.
 * Expected: an Eva invalid-conversion (or equivalent) alarm. */
extern double __VERIFIER_nondet_double(void);

int main(void) {
    double d = __VERIFIER_nondet_double();
    return (int)d;
}
