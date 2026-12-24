/* The bounds check fires inside a callee that receives an external index.
 * Expected: an Eva alarm at the __cplus_bounds_check assertion in read_at. */
extern int __VERIFIER_nondet_int(void);

static int read_at(int i) {
    int values[4] = {10, 20, 30, 40};
    return values[i];
}

int main(void) {
    int i = __VERIFIER_nondet_int();
    return read_at(i);
}
