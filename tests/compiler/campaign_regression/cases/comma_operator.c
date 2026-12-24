/* A valid comma operator with side-effecting left operands; must be
 * accepted in STRICT mode and produce the expected output. */
#include <stdio.h>
static int g(int x) { return x + 1; }
int main(void) {
    int r = (g(1), g(2));
    int i = 0, s = 0;
    for (i = 0, s = 0; i < 4; i++, s += i) { }
    printf("%d %d %d\n", r, i, s);
    return 0;
}
