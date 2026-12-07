/* P1.4 compile-pass: an in-range function-pointer array access, including a
 * run-time index, must compile and run cleanly. */
static int inc(int x) { return x + 1; }
static int dbl(int x) { return x * 2; }

int main(int argc, char **argv) {
    (void)argv;
    int (*tab[2])(int) = {inc, dbl};
    int pick = argc % 2;    /* run-time in-range index */
    int a = tab[0](10);     /* constant in-range */
    int b = tab[pick](10);  /* run-time in-range */
    return (a == 11 && (b == 11 || b == 20)) ? 0 : 1;
}
