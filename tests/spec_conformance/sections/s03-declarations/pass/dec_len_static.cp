/* spec: DEC-7 -- .len folds to the element count of a fixed-size array. */
#include <stdio.h>

int main(void) {
    int values[] = {10, 20, 30, 40};
    _Static_assert(values.len == 4, "fixed array length folds");
    printf("len %zu\n", (size_t)values.len);
    return 0;
}
