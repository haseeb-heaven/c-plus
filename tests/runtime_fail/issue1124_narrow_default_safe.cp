#include <stdio.h>

/* issue #1124: out-of-range implicit integer narrowing traps in the default
 * Safe-mode build, not only under --sanitize=none. */
int main(int argc, char **argv) {
    (void)argv;
    int x = argc + 300;
    unsigned char c = x;
    printf("%d\n", (int)c);
    return 0;
}
