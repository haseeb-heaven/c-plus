/* A divisor from external input may be zero.  Safe mode rejects the
 * unprovable division, so the manifest checks legacy C mode.
 * Expected: an Eva division-by-zero alarm. */
extern int __VERIFIER_nondet_int(void);

int main(void) {
    int d = __VERIFIER_nondet_int();
    return 10 / d;
}
