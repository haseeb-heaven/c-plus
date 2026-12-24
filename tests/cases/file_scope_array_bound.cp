/* Regression: a file-scope array whose bound is an expression (1 << 16)
 * must not be wrapped in a runtime bounds check (which turned it into a VLA
 * declaration at file scope). */
#include <stdio.h>

static unsigned char arena_bytes[1 << 16];

int main(void) {
    arena_bytes[0] = 7;
    arena_bytes[(1 << 16) - 1] = 9;
    printf("%d %d %lu\n", arena_bytes[0], arena_bytes[65535],
           (unsigned long)sizeof(arena_bytes));
    return 0;
}
