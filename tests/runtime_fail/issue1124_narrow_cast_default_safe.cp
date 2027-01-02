#include <stdio.h>

/* issue #1124: an explicit narrowing cast is guarded in the default
 * Safe-mode build just like the implicit conversion. */
int main(int argc, char **argv) {
    (void)argv;
    int x = argc + 300;
    unsigned char c = (unsigned char)x;
    printf("%d\n", (int)c);
    return 0;
}
