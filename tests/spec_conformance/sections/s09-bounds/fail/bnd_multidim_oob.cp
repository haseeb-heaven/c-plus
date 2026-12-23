/* spec: BND-1 -- per-dimension extents are tracked. */
#include <stdio.h>

static int grid[4][4];

int main(void) {
    grid[0][4] = 1;
    printf("%d\n", grid[0][0]);
    return 0;
}
