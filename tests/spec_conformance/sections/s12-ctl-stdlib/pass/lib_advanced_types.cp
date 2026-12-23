/* spec: LIB-5 -- fixed-width aliases are the stdint types. */
#include <stdio.h>
#include "stdlib/advanced_types.hp"

int main(void) {
    int8 small = -1;
    uint64 wide = 1;
    printf("%zu %zu %d %llu\n", sizeof(int8), sizeof(uint64), (int)small,
           (unsigned long long)wide);
    return 0;
}
