/* Reading a stack variable that is only conditionally initialized.  The C+
 * safe-mode lowering rejects it, so the manifest checks legacy C mode where
 * the backend's uninitialized-value analysis has to catch it.
 * Expected: an Eva alarm for the uninitialized read. */
extern int __VERIFIER_nondet_int(void);

int main(void) {
    int x;
    if (__VERIFIER_nondet_int()) x = 1;
    return x;
}
