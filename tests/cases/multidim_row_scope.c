/* Valid: same-named 2D arrays in different functions keep their own row
 * extent.  tiles[2][4] in first() must have its inner subscript checked
 * against 4, not against the row length of an unrelated tiles[4][2]
 * declared in second() (the maps were once keyed by bare name). */
#include <stdio.h>

static int first(unsigned int row, unsigned int column) {
    static const unsigned char tiles[2][4] = {
        { 44, 46, 48, 46 },
        { 45, 47, 48, 47 }
    };
    return tiles[row & 1][column & 3];
}

static int second(unsigned int row, unsigned int column) {
    static const unsigned char tiles[4][2] = {
        { 32, 33 }, { 34, 35 }, { 36, 37 }, { 38, 39 }
    };
    return tiles[row & 3][column & 1];
}

int main(void) {
    volatile unsigned int limit = 8;
    int sum = 0;
    for (unsigned int index = 0; index < limit; index++)
        sum += first(index, index) + second(index, index);
    printf("%d\n", sum);
    return 0;
}
