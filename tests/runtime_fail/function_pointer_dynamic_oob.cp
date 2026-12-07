/* P1.4 function-pointer array bounds: an index only known at run time must be
 * caught by the runtime bounds check, and an indirect call through an
 * out-of-range slot must not bypass it. */
static int f(int x) { return x + 1; }

int main(int argc, char **argv) {
    (void)argv;
    int (*tab[2])(int) = {f, f};
    int i = argc + 4;   /* run-time value 5, outside [0, 2) */
    return tab[i](1);
}
