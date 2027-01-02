#include <stdio.h>

/* issue #1123: `typedef Row *RowPtr;` keeps the row's inner bound so
 * `r[1][j]` is guarded like the direct `Row *r` form. */
typedef int Row[3];
typedef Row *RowPtr;
int main(int argc, char **argv) {
    (void)argv;
    Row m[2] = {{1, 2, 3}, {4, 5, 6}};
    RowPtr r = m;
    int j = argc + 30;
    r[1][j] = 1;
    printf("survived %d\n", r[1][0]);
    return 0;
}
