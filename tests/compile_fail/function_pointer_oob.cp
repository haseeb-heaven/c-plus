/* P1.4 function-pointer array bounds: a constant index past a function-pointer
 * array is rejected at compile time. */
static int f(int x) { return x + 1; }

int main(void) {
    int (*tab[2])(int) = {f, f};
    return tab[5](1); /* [CPLUS-SAFE-BOUNDS] index 5 outside 'tab' */
}
