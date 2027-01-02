#include <stdio.h>

/* issue #1123: `typedef Row Grid[2];` inherits Row's inner extent, so the
 * inner subscript `g[0][j]` is guarded against the 3-element row. */
typedef int Row[3];
typedef Row Grid[2];
int main(int argc, char **argv) {
    (void)argv;
    Grid g = {{1, 2, 3}, {4, 5, 6}};
    int j = argc + 30;
    g[0][j] = 1;
    printf("survived %d\n", g[0][0]);
    return 0;
}
