#include <stddef.h>
/* SAFE: both loop indices have constant proven bounds for a 2x3 array. */
int grid_sum(void) {
    int grid[2][3] = {{1,2,3},{4,5,6}};
    int sum = 0;
    for (size_t i = 0; i < 2; ++i)
        for (size_t j = 0; j < 3; ++j) sum += grid[i][j];
    return sum;
}

int main(void) { return 0; }
